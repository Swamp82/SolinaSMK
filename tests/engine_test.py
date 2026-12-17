#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The engine on a computer: tuning, aliasing, the registers, the bass, the envelope modes, levels, silence at rest.
   python3 tests/engine_test.py HOSTPROGRAM        (built by tests/run_host.sh)"""
import subprocess, sys, tempfile, wave
from pathlib import Path
import numpy as np

exe = str(Path(sys.argv[1]).resolve())
tmp = Path(tempfile.mkdtemp())
fails = 0


def ok(c, what):
    global fails
    print(("  ok    " if c else "  FAIL  ") + what)
    fails += not c


def render(lines, end, stops, cc=()):
    """faders up, modulation etc. as asked, the script; -> float stereo"""
    s = ["1 fader 0 127", "1 fader 1 0", "1 fader 2 0", "1 fader 3 127"]
    s += [f"500 midi 0xB0 {102 + i} {127 if stops >> i & 1 else 0}" for i in range(8)]
    s += [f"510 midi 0xB0 {n} {v}" for n, v in [(74, 127), (91, 0), *cc]]
    (tmp / "s.txt").write_text("\n".join([*s, *lines, f"{end} end"]) + "\n")
    subprocess.run([exe, str(tmp / "o"), str(tmp / "s.txt")], check=True, stdout=subprocess.DEVNULL)
    w = wave.open(str(tmp / "o.wav"))
    return np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2).astype(float)


def at(x, a, b):
    return x[a * 441 // 10:b * 441 // 10]


def db(x):
    return 20 * np.log10(max(np.sqrt((x ** 2).mean()), 1e-3) / 32768)


def spec(x):
    x = x.mean(1)
    n = len(x) * 8
    return np.fft.rfftfreq(n, 1 / 44100), np.abs(np.fft.rfft(x * np.blackman(len(x)), n))


CB, VC, VA, VN, TR, HN, MO, PH = (1 << i for i in range(8))
on = lambda t, n: f"{t} midi 0x90 {n} 100"
off = lambda t, n: f"{t} midi 0x80 {n} 0"

for stops, note, f0, name in [(VA, 69, 440, "VIOLA A4 at 8'"), (VN, 69, 880, "VIOLIN A4 at 4'"), (VC, 45, 110, "CELLO A2 at 8'"),
                              (CB, 45, 55, "CONTRABASS A2 at 16'"), (TR, 57, 220, "TRUMPET A3"), (HN, 57, 220, "HORN A3")]:
    f, m = spec(at(render([on(1000, note)], 4000, stops), 1500, 3900))
    i = np.argmax(m * ((f > f0 * .97) & (f < f0 * 1.03)))
    below = m[(f > 25) & (f < f0 * .9)].max()
    ok(abs(1200 * np.log2(f[i] / f0)) < 1 and below < m.max() / 300, f"{name}: {f[i]:.2f} Hz, nothing below it ({20 * np.log10(below / m.max()):.0f} dB)")

for note in (72, 84, 96):
    f0 = 440 * 2 ** ((note - 69) / 12)
    f, m = spec(at(render([on(1000, note)], 4000, VA), 1500, 3900))
    near = np.abs(f / f0 - np.round(f / f0)) * f0 < 12
    al = m[(~near) & (f > 25) & (f < 12000)].max()
    ok(al < m.max() / 250, f"aliasing, note {note}: {20 * np.log10(al / m.max()):.0f} dB")

x = render([on(1000, 48), on(2000, 52), off(3000, 48)], 4500, VC)
pk = lambda a, b: (lambda f, m: f[np.argmax(m)])(*spec(at(x, a, b)))
ok(abs(pk(2300, 2900) - 130.8) < 2 and abs(pk(3300, 4300) - 164.8) < 2, "the bass is one note, the lowest; let go, the next one plays")
ok(db(at(render([on(1000, 72)], 2500, VC), 1200, 2400)) < -100, "no bass above the split")

rel = lambda x: db(at(x, 2300, 2700)) - db(at(x, 1500, 1900))
long = [(72, 100), (73, 0)]
x = render([on(1000, 60), off(2000, 60), off(2000, 64)], 4000, VA, long)
ok(-12 < rel(x) < -1, f"SUSTAIN: the note rings on ({rel(x):.1f} dB)")
seq = [on(1000, 60), on(1000, 76), off(2000, 60)]


def line(x, f0, a, b):
    f, m = spec(at(x, a, b))
    return 20 * np.log10(m[(f > f0 * .98) & (f < f0 * 1.02)].max())


d = [line(x, 261.6, 2300, 2700) - line(x, 261.6, 1500, 1900) for x in (render(seq, 4000, VA, long + [(111, v)]) for v in (0, 127))]
ok(d[0] > -12 and d[1] < -40, f"let go under a held key: PER KEY it rings ({d[0]:.0f} dB), SHARED it stops ({d[1]:.0f} dB)")
x = render([on(1000, 60), off(2000, 60)], 4000, VA, long + [(111, 127)])
ok(-12 < rel(x) < -1, f"SHARED: the last key rings on ({rel(x):.1f} dB)")
x = render([on(1000, 60)], 5000, VA, [(73, 90)])
ok(db(at(x, 1000, 1060)) < db(at(x, 3500, 4500)) - 12, "CRESCENDO fades in")

x = render([on(1000, 60)], 6000, VA | MO)
ok(db((at(x, 1500, 5900) @ [[.5], [-.5]])) > db(at(x, 1500, 5900)) - 15, "MODULATION is wide")
side = lambda x: db(x @ [[.5], [-.5]]) - db(x @ [[.5], [.5]])
std, vin = (at(render([on(1000, n) for n in (48, 55, 60, 64)], 12000, VA | VN | MO, [(112, v)]), 1500, 11900) for v in (0, 127))
ok(abs(db(vin) - db(std)) < 1.5 and side(vin) > side(std) + 1, f"VINTAGE: as loud ({db(vin) - db(std):+.1f} dB), wider (side {side(std):.1f} -> {side(vin):.1f} dB)")
x = render([on(1000, 72), "2000 midi 0xB0 112 127", "3000 midi 0xB0 112 0"], 4000, VA | MO)
hp = lambda a, b: np.abs(np.diff(at(x, a, b).mean(1), 2)).max()
ok(max(hp(1990, 2060), hp(2990, 3060)) < 1.5 * hp(1500, 1950), "VINTAGE on and off without a click")
for v in (0, 127):
    x = render([on(1000, 60)], 9000, VA | MO, [(112, v), (93, 127), (94, 127)])
    ok(db(at(x, 1500, 8900)) < -10 and db(at(x, 1500, 8900)) > -40, f"DEPTH and SPEED at the top, VINTAGE {v > 0}: {db(at(x, 1500, 8900)):.1f} dB")
for c in (0, 127):
    x = render([on(1000, 48)], 9000, VA | PH, [(110, c), (95, 60)])
    e = [db(at(x, t, t + 100)) for t in range(1500, 8800, 100)]
    ok(max(e) - min(e) > 1 and max(e) < -8, f"PHASER moves, COLOR {c > 0}: {min(e):.1f} .. {max(e):.1f} dB")

two = [48, 52, 55, 60, 64, 67, 72, 76, 79, 84]
x = render([on(1000 + i, n) for i, n in enumerate(two)], 5000, 0x7F, [(91, 40)])
p = np.abs(at(x, 1500, 4900))
ok((p > 16384).mean() < .12, f"ten keys, every stop: {db(at(x, 1500, 4900)):.1f} dB, bent by the clip {100 * (p > 16384).mean():.1f} % of the time")
one = db(at(render([on(1000, 60)], 3000, VA | VN | MO), 1500, 2900))
ok(one > -34, f"one key, VIOLA + VIOLIN: {one:.1f} dB")
x = render([on(1000 + n // 8, n) for n in range(128)] + ["4000 midi 0xB0 123 0"], 16000, 0xFF,
           [(91, 127), (93, 127), (94, 127), (95, 127), (110, 127), (112, 127), (72, 40)])
ok(np.abs(x).max() <= 32767 and db(at(x, 14000, 15900)) < -75, f"all 128 notes, every control up: survives, then silent ({db(at(x, 14000, 15900)):.0f} dB)")
for lo in ("0xE0 0 0", "0xE0 127 127"):
    x = render([on(1000, 0), on(1000, 127), f"1500 midi {lo}", f"1600 midi 0xB0 1 127"], 4000, 0xFF)
    ok(np.isfinite(x).all(), f"the lowest and highest note, bend {lo}")

# ---- the rhythm machine (pops.h; SEQ 15, PLAY 16; its pads: 0-9 the rhythms, 14 A / B, 15 TAP)
pad = lambda t, n: [f"{t} pad {n} 100", f"{t + 40} pad {n} 0"]


def hits(x, a, b, lo=2500):
    """the times something is struck: the level of 5 ms jumps up"""
    y = at(x, a, b).mean(1)
    e = np.sqrt((y[:len(y) // 220 * 220].reshape(-1, 220) ** 2).mean(1))
    out = [i for i in range(2, len(e)) if e[i] > 2 * e[i - 2] and e[i] > e.max() * .12]
    return [i * 220 / 44100 for j, i in enumerate(out) if j == 0 or i - out[j - 1] > 6]


x = render(["1000 btn 15", *pad(1200, 8), "1500 btn 16", "9500 btn 16"], 12000, 0)   # March 2/4: a hit every quarter
h = np.diff(hits(x, 1400, 9400))
ok(len(h) > 12 and abs(np.median(h) - .5) < .006, f"rhythm: a quarter every {1000 * np.median(h):.0f} ms at 120 BPM ({len(h) + 1} hits)")
ok(db(at(x, 2000, 9000)) > -35 and db(at(x, 11500, 11900)) < -90, f"PLAY starts and stops it: {db(at(x, 2000, 9000)):.1f} dB, then silence")
x = render(["1000 btn 15", *pad(1200, 8), *[p for t in (1500, 1875, 2250, 2625, 3000) for p in pad(t, 15)], "3500 btn 16"], 9000, 0)
h = np.diff(hits(x, 3400, 8900))
ok(abs(np.median(h) - .375) < .006, f"TAP every 375 ms: 160 BPM, a quarter every {1000 * np.median(h):.0f} ms")
room = []
for v in (0, 127):
    x = render(["1000 btn 15", *pad(1200, 8), "1300 btn 1", "1350 fader 3 0", f"1400 fader 3 {v}", "1500 btn 16", "4600 btn 16"], 13000, 0)
    room.append([db(at(x, 2000, 4500)), db(at(x, 4850, 5100)), db(at(x, 12500, 12900))])
ok(room[1][1] > room[0][1] + 20 and room[1][1] < room[1][0] - 3 and max(room[0][2], room[1][2]) < -90,
   f"MINI POPS REVERB rings on after STOP ({room[0][1]:.0f} -> {room[1][1]:.0f} dB) and dies away")
chord = [on(3000, n) for n in (48, 60, 64, 67)]
a = render(chord, 6000, VA | VN | MO | PH)
b = render(["1000 btn 15", *pad(1200, 2), *pad(1500, 11), *pad(1800, 14), *chord], 6000, VA | VN | MO | PH)
ok((a == b).all(), "the strings do not notice its screen and pads")
x = render(["1000 btn 15", *pad(1100, 7), "1300 pad 1 100", "1310 pad 2 100", "1320 pad 3 100", "1330 pad 6 100", "1500 enc 2 50",
            *[f"{1600 + 20 * i} fader {i // 2} {v}" for i, v in enumerate((0, 127, 1, 127, 1, 127))], "1800 btn 1", "1850 fader 3 0", "1900 fader 3 127", "2000 btn 16", *[on(2100 + i, n) for i, n in enumerate(two)]], 9000, 0x7F, [(91, 40)])
ok(np.abs(x).max() < 32767 and (np.abs(at(x, 2500, 8900)) > 30000).mean() < .02,
   f"five rhythms, the extras and the room at full under ten keys: peak {np.abs(x).max():.0f}, above 30000 {100 * (np.abs(at(x, 2500, 8900)) > 30000).mean():.2f} % of the time")
sys.exit(print("SOME TESTS FAILED") or 1 if fails else print("ENGINE OK"))
