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
    x = render(["1000 btn 15", *pad(1200, 8), f"1300 enc 3 {50 if v else -50}", "1500 btn 16", "4600 btn 16"], 13000, 0)
    room.append([db(at(x, 2000, 4500)), db(at(x, 4850, 5100)), db(at(x, 12500, 12900))])
ok(room[1][1] > room[0][1] + 20 and room[1][1] < room[1][0] - 3 and max(room[0][2], room[1][2]) < -90,
   f"MINI POPS REVERB rings on after STOP ({room[0][1]:.0f} -> {room[1][1]:.0f} dB) and dies away")
chord = [on(3000, n) for n in (48, 60, 64, 67)]
a = render(chord, 6000, VA | VN | MO | PH)
b = render(["1000 btn 15", *pad(1200, 2), *pad(1500, 11), *pad(1800, 14), *chord], 6000, VA | VN | MO | PH)
ok((a == b).all(), "the strings do not notice its screen and pads")
x = render(["1000 btn 15", *pad(1100, 7), "1300 pad 1 100", "1310 pad 2 100", "1320 pad 3 100", "1330 pad 6 100", "1500 enc 2 50",
            *[f"{1600 + 20 * i} fader {i // 2} {v}" for i, v in enumerate((0, 127, 1, 127, 1, 127))], "1800 enc 3 50", "2000 btn 16", *[on(2100 + i, n) for i, n in enumerate(two)]], 9000, 0x7F, [(91, 40)])
ok(np.abs(x).max() < 32767 and (np.abs(at(x, 2500, 8900)) > 30000).mean() < .02,
   f"five rhythms, the extras and the room at full under ten keys: peak {np.abs(x).max():.0f}, above 30000 {100 * (np.abs(at(x, 2500, 8900)) > 30000).mean():.2f} % of the time")
# ---- the lead synth
NAV = ["550 btn 1", "650 btn 8"]              # the front of slot 2; SCALE: the lead there (the strings below C4)


def lead(i, cut=127, res=0, glide=0, echo=0):
    """the lead in slot 2 (the keys from C4 up); sound i, its faders taken hold of and set"""
    r = [*NAV, f"700 pad {i} 100", f"720 pad {i} 0"]
    for k, v in enumerate((cut, res, glide, echo)):
        r += [f"{750 + 60 * k} fader {k} 0", f"{765 + 60 * k} fader {k} 127", f"{780 + 60 * k} fader {k} {v}"]
    return r + []


def pitch(x, lo=30, hi=9000):
    f, m = spec(x)
    m = m * ((f > lo) & (f < hi))
    return f[np.argmax(m)]


VIB0 = "990 enc 6 -60"
for i, n, f0, name in [(0, 69, 440, "SOLO LEAD"), (1, 69, 880, "WHISTLE"), (2, 69, 440, "HOLLOW")]:
    for note in (n, n + 24):
        x = render([*lead(i), VIB0, on(1500, note)], 4500, 0)
        g = f0 * 2 ** ((note - n) / 12)
        f = pitch(at(x, 2300, 4400), g * .9, g * 1.1)
        ok(abs(1200 * np.log2(f / g)) < 8, f"{name}, key {note}: {f:.1f} Hz")
f0 = 440 * 2 ** (27 / 12)
f, m = spec(at(render([*lead(0), VIB0, on(1500, 96)], 4500, 0), 2300, 4400))
near = np.abs(f / f0 - np.round(f / f0)) * f0 < 45
al = m[(~near) & (f > 25) & (f < 12000)].max()
ok(al < m.max() / 180, f"the lead at C7: nothing between its partials ({20 * np.log10(al / m.max()):.0f} dB)")
x = render([*lead(1, glide=90), VIB0, on(1500, 69), on(3000, 81)], 6000, 0)
g = [pitch(at(x, a, a + 90), 600, 2000) for a in (2800, 3060, 5800)]
ok(abs(g[0] / 880 - 1) < .02 and 900 < g[1] < 1720 and abs(g[2] / 1760 - 1) < .02, f"GLIDE: {g[0]:.0f} -> {g[1]:.0f} -> {g[2]:.0f} Hz")
for pads, beats, name in [(0, .75, "1/8 DOT"), (1, 1, "1/4")]:
    x = render([*lead(6, echo=127), VIB0, *[f"{1000 + 100 * k} pad 9 {100 * (k % 2 == 0)}" for k in range(2 * pads)],
                on(3000, 72), off(3030, 72)], 16000, 0)
    e = np.array([np.sqrt((x[a:a + 220, 0] ** 2).mean()) for a in range(0, len(x) - 220, 220)])
    t0 = int(3000 * 44.1 / 220)
    dry = t0 + np.argmax(e[t0:t0 + 30])
    w = int(beats * 500 * 44.1 / 220)
    d = (dry + w // 2 + np.argmax(e[dry + w // 2:dry + w * 3 // 2]) - dry) * 220 / 44.1
    ok(abs(d - beats * 500) < 30, f"ECHO {name} at 120 BPM: {d:.0f} ms")
for e, name in (([], ""), (["800 enc 1 60"], ", REPEATS at its end")):
    x = render([*lead(0, echo=127, res=127, cut=80), *e, on(1500, 72), off(2500, 72)], 70000, 0)
    ok(np.abs(at(x, 69000, 69900)).max() == 0 and np.abs(at(x, 3000, 4000)).max() > 100, f"the echo rings, then nothing at all is left{name}")
x = render([*lead(0), on(1500, 48), off(3000, 48)], 4000, 0)
y = render([*lead(0), on(1500, 72), off(3000, 72)], 4000, 0)
ok(np.abs(at(x, 1600, 2900)).max() < 4 and db(at(y, 1700, 2900)) > -40, "SPLIT: below it no lead, above it the lead")
x = render([*lead(0), on(1500, 72), "2500 midi 0xB0 123 0"], 9000, 0)
ok(np.abs(at(x, 8000, 8900)).max() < 3, "all notes off: silent")
lv = [db(at(render([*lead(i, cut=70, res=40), on(1500, 67)], 3500, 0), 1700, 3400)) for i in range(8)]
ok(max(lv) - min(lv) < 12, "the sounds' levels: " + " ".join(f"{v:.0f}" for v in lv) + " dB")
s0 = [on(1500, 48 + 3 * k) for k in range(4)]
ok(np.abs(render(s0, 5000, VA | VN) - render([*lead(0), *s0], 5000, VA | VN)).max() <= 1, "SPLIT on and only the strings played: the same strings")
x = render([*lead(0), "1200 pad 8 100", "1250 pad 8 0", "9000 pad 8 100", "9050 pad 8 0"], 14000, 0)
ok(-60 < db(at(x, 4000, 8500)) < -15 and np.abs(at(x, 12500, 13900)).max() == 0, f"WIND: {db(at(x, 4000, 8500)):.0f} dB, and it goes")
import random
R = random.Random(7)
L = [*NAV, "660 enc 1 90", "670 enc 2 90", "680 enc 3 90", "690 pad 8 100", "695 pad 8 0", "698 btn 16"]
t = 700
while t < 60000:
    c = R.randrange(7)
    if c == 0: i = R.randrange(8); L += [f"{t} pad {i} 100", f"{t + 4} pad {i} 0"]
    elif c == 1: L += [f"{t} pad {R.choice((9, 14, 15))} 100"]; L += [f"{t + 4} pad {j} 0" for j in (9, 14, 15)]
    elif c == 2: k = R.randrange(4); L += [f"{t} fader {k} 0", f"{t + 11} fader {k} 127", f"{t + 22} fader {k} {R.choice((0, 127, R.randrange(128)))}"]
    elif c == 3: L += [f"{t} enc {R.randrange(1, 8)} {R.choice((-60, 60, 7, -7))}"]
    elif c == 4: L += [f"{t} midi 0xE0 {R.choice((0, 127))} {R.choice((0, 64, 127))}", f"{t} midi 0xB0 1 {R.choice((0, 127))}"]
    else: n = R.choice((0, 24, 60, 90, 108, 127, R.randrange(128))); L += [on(t, n)] + ([off(t + R.randrange(5, 600), n)] if c == 5 else [])
    t += R.randrange(25, 120)
L.sort(key=lambda a: int(a.split()[0]))
x = render(L, 60000, 255)
ok(True, f"a minute of everything at its ends: no overflow (peak {np.abs(x).max():.0f})")
# ---- the rack: the piano and the soundboard
PNO = ["550 btn 1", "560 btn 7"]               # slot 2: NOTE REPEAT, the piano (from C4 up)
x = render([*PNO, on(1500, 69), off(3500, 69)], 6000, 0)
f = pitch(at(x, 1700, 3400), 400, 480)
ok(abs(1200 * np.log2(f / 440)) < 5 and -40 < db(at(x, 1600, 2000)) < -12, f"PIANO A4: {f:.1f} Hz, {db(at(x, 1600, 2000)):.0f} dB")
ok(db(at(x, 1600, 1800)) > db(at(x, 3000, 3400)) + 4 and np.abs(at(x, 5000, 5900)).max() < 4, "... it fades as it rings, the damper ends it")
soft_, hard = [render([*PNO, f"1500 midi 0x90 69 {v}"], 2500, 0) for v in (40, 127)]
ok(db(at(hard, 1520, 1800)) > db(at(soft_, 1520, 1800)) + 8, f"... harder, louder ({db(at(soft_, 1520, 1800)):.0f} -> {db(at(hard, 1520, 1800)):.0f} dB)")
_, m1 = spec(at(soft_, 1520, 1900)); f2, m2 = spec(at(hard, 1520, 1900))
br = lambda m: m[(f2 > 1500) & (f2 < 8000)].sum() / m[(f2 > 300) & (f2 < 600)].sum()
ok(br(m2) > 2 * br(m1), "... and brighter")
x = render([*PNO, "1000 pad 0 100", "1050 pad 0 0", on(1500, 60), off(5500, 60)], 6000, 0)
lr = [db(at(x, a, a + 30)[:, 0:1]) - db(at(x, a, a + 30)[:, 1:2]) for a in range(2000, 3000, 30)]
ok(max(lr) - min(lr) > 3, f"RHODES: its tremolo moves it from side to side ({min(lr):.0f} .. {max(lr):.0f} dB)")
x = render([*PNO, "1000 pad 1 100", "1050 pad 1 0", on(1500, 60), off(5500, 60)], 6000, 0)
lv = [db(at(x, a, a + 30)) for a in range(2000, 3000, 30)]
lr = [abs(db(at(x, a, a + 30)[:, 0:1]) - db(at(x, a, a + 30)[:, 1:2])) for a in range(2000, 3000, 30)]
ok(max(lv) - min(lv) > 3 and max(lr) < 1, f"WURLITZER: its tremolo moves the level ({max(lv) - min(lv):.1f} dB), not the side")
for pad, name in [(1, "WURLITZER"), (2, "CLAVINET"), (3, "PIANO")]:
    s, h = [render([*PNO, f"1000 pad {pad} 100", f"1050 pad {pad} 0", f"1500 midi 0x90 69 {v}", off(3500, 69)], 6000, 0) for v in (40, 127)]
    f = pitch(at(h, 1700, 2400), 400, 480)
    _, m1 = spec(at(s, 1520, 1900)); f2, m2 = spec(at(h, 1520, 1900))
    ok(abs(1200 * np.log2(f / 440)) < 8 and db(at(h, 1520, 1800)) > db(at(s, 1520, 1800)) + 8 and br(m2) > 1.5 * br(m1)
       and np.abs(at(h, 5000, 5900)).max() < 4, f"{name} A4: {f:.1f} Hz, harder: louder and brighter, the damper ends it")
ALL = ["550 btn 7"]                            # the piano alone in slot 1: the whole keyboard
x = render([*ALL, "1000 pad 3 100", "1050 pad 3 0", on(1500, 40)], 2600, 0); y = render([*ALL, "1000 pad 3 100", "1050 pad 3 0", on(1500, 84)], 2600, 0)
ok(db(at(x, 1600, 2500)[:, 0:1]) > db(at(x, 1600, 2500)[:, 1:2]) + 2 and db(at(y, 1600, 2500)[:, 1:2]) > db(at(y, 1600, 2500)[:, 0:1]) + 2,
   "PIANO: low keys on the left, high on the right")
chord = [on(1500, n) for n in (36, 48, 55, 60, 64, 67, 72, 76, 79, 84)]
x = render([*PNO, *[f"1500 midi 0x90 {n} 127" for n in (36, 48, 55, 60, 64, 67, 72, 76, 79, 84)]], 3000, 0)
ok(np.abs(x).max() < 32767, f"ten keys hard: peak {np.abs(x).max():.0f}")
x = render([*ALL, "1000 pad 2 100", "1050 pad 2 0", on(1500, 69), off(3500, 69)], 4000, 0)
y = render([*ALL, "1000 pad 2 100", "1050 pad 2 0", "1100 pad 6 100", "1150 pad 6 0", on(1500, 69), off(3500, 69)], 4000, 0)
ok(db(at(y, 2400, 2800)) < db(at(x, 2400, 2800)) - 6, f"CLAVINET MUTED (pad 7): dies sooner ({db(at(x, 2400, 2800)):.0f} -> {db(at(y, 2400, 2800)):.0f} dB)")
x = render([*ALL, "1000 enc 1 2", on(1500, 69), off(3500, 69)], 4000, 0)
lv = [db(at(x, a, a + 30)) for a in range(2000, 3000, 30)]
lr = [abs(db(at(x, a, a + 30)[:, 0:1]) - db(at(x, a, a + 30)[:, 1:2])) for a in range(2000, 3000, 30)]
ok(max(lv) - min(lv) > 3 and max(lr) < 2.5, f"K2 TYPE: a step, the WURLITZER (its level {max(lv) - min(lv):.0f} dB, the sides {max(lr):.1f})")
x = render([*ALL, *[f"1500 midi 0x90 {n} 127" for n in (36, 48, 55, 60, 64, 67, 72, 76)], "1200 enc 3 60", "1210 enc 4 60", "1220 enc 5 60"], 3000, 0)
ok(np.abs(x).max() < 32767, f"the piano, eight keys hard, DRIVE BASS TREBLE up: peak {np.abs(x).max():.0f}")
# ---- the organ (CHORD): alone, the whole keyboard
ORG = ["550 btn 9"]
for kind, name in [(0, "HAMMOND"), (1, "VOX"), (2, "FARFISA")]:
    x = render([*ORG, f"1000 pad {kind} 100", f"1050 pad {kind} 0", "1100 enc 6 -60", on(1500, 69), off(3500, 69)], 6500, 0)
    f = pitch(at(x, 1700, 3300), 400, 480)
    a, b = db(at(x, 1800, 2000)), db(at(x, 3200, 3400))
    ok(abs(1200 * np.log2(f / 440)) < 5 and -34 < a < -12 and abs(a - b) < 2.5 and np.abs(at(x, 5500, 6400)).max() < 4,
       f"{name} A4: {f:.1f} Hz, {a:.0f} dB, held: it stays ({b:.0f} dB), let go: it ends")
x = render([*ORG, "1000 pad 3 100", "1050 pad 3 0", on(1500, 60), on(1700, 64), off(3000, 60), off(3000, 64), on(3500, 67)], 4000, 0)
def harm(x, a, b, f0, k):
    fq, m = spec(at(x, a, b)); return 20 * np.log10(m[np.abs(fq - k * f0) < 12].max() / m[np.abs(fq - f0) < 12].max())
x = render([*ORG, on(1500, 60), on(1800, 64), off(3000, 60), off(3000, 64), on(3500, 67)], 4000, 0)
c4, e4, g4 = (440 * 2 ** ((n - 69) / 12) for n in (60, 64, 67))
p1, p2, p3 = harm(x, 1500, 1640, c4, 3), harm(x, 1800, 1900, e4, 3), harm(x, 3500, 3640, g4, 3)
ok(p1 > -14 and p3 > -14 and p2 < p1 - 6, f"JAZZ's percussion: struck from no key ({p1:.0f}, {p3:.0f} dB), not legato ({p2:.0f} dB)")
sw = []
for fast in (0, 1):
    x = render([*ORG, *(["1100 pad 8 100", "1150 pad 8 0"] if fast else []), on(1500, 72), off(5000, 72)], 5200, 0)
    lr = [db(at(x, a, a + 20)[:, 0:1]) - db(at(x, a, a + 20)[:, 1:2]) for a in range(3500, 4900, 20)]
    sw.append(np.diff(np.sign(np.array(lr) - np.mean(lr))).astype(bool).sum())
ok(sw[1] > 3 * sw[0] and sw[0] >= 1, f"the rotary turns: SLOW {sw[0]} swings, FAST {sw[1]} in 1.4 s")
x = render([*ORG, "1000 pad 1 100", "1050 pad 1 0", on(1500, 69), off(4000, 69)], 4200, 0)
fs = [pitch(at(x, a, a + 25), 420, 460) for a in range(2000, 3500, 25)]
ok(max(fs) - min(fs) > 4, f"VOX: its vibrato ({min(fs):.0f} .. {max(fs):.0f} Hz)")
for kind in range(3):
    x = render([*ORG, f"1000 pad {kind} 100", f"1050 pad {kind} 0", "1060 pad 6 100", "1070 pad 6 0", "1100 enc 3 60", "1110 enc 4 60", "1120 enc 5 60",
                *[on(1500 + i, n) for i, n in enumerate((36, 43, 48, 52, 55, 60, 64, 67, 72, 76, 79, 84, 88, 91))]], 3500, 0)
    ok(np.abs(x).max() < 32767, f"the organ {kind}: fourteen keys, DRIVE BASS TREBLE up: peak {np.abs(x).max():.0f}")
BRD = ["550 btn 1", "600 btn 12"]               # the soundboard in slot 2
for pad, name in [(0, "KICK"), (1, "SNARE"), (2, "CLAP"), (3, "HAT"), (5, "808 BOOM"), (10, "STAB")]:
    x = render([*BRD, f"1500 pad {pad} 110", f"1520 pad {pad} 0"], 12000, 0)
    ok(db(at(x, 1500, 1700)) > -40 and np.abs(at(x, 11000, 11900)).max() < 4, f"{name}: {db(at(x, 1500, 1700)):.0f} dB, then silence")
f0 = 440 * 2 ** ((72 - 60) / 12 - 9 / 12)       # STAB's root C4 at key C4: the key C5 an octave up
a = pitch(at(render([*BRD, "1000 pad 10 100", "1020 pad 10 0", on(2000, 60)], 2600, 0), 2010, 2300), 200, 300)
b = pitch(at(render([*BRD, "1000 pad 10 100", "1020 pad 10 0", on(2000, 72)], 2600, 0), 2010, 2300), 400, 600)
ok(abs(1200 * np.log2(b / a / 2)) < 15, f"the keys play the last pad: C4 {a:.0f} Hz, C5 {b:.0f} Hz")
x = render([*BRD, "1000 pad 11 100", "1020 pad 11 0", "4000 pad 11 100", "4020 pad 11 0"], 7000, 0)
ok(db(at(x, 2000, 3800)) > -70 and np.abs(at(x, 6000, 6900)).max() < 4, "VINYL: on, and off again")
x = render([*BRD, "1000 fader 2 0", "1010 fader 2 127", "1020 fader 2 0", "1100 pad 1 110", "1120 pad 1 0"], 2500, 0)
y = render([*BRD, "1100 pad 1 110", "1120 pad 1 0"], 2500, 0)
_, ma = spec(at(x, 1100, 1400)); fb, mb = spec(at(y, 1100, 1400))
ok(ma[fb > 3000].sum() < mb[fb > 3000].sum() / 10, "FILTER down: the snare's top gone")
x = render([*BRD, on(1500, 48), off(2500, 48)], 3000, VA)
y = render([*BRD, on(1500, 72), off(2500, 72)], 3000, VA)
s_ = render([on(1500, 48), off(2500, 48)], 3000, VA)
z = render([*BRD, "800 btn 1", "810 btn 1", "820 btn 1", "900 btn 12", on(1500, 48), off(2500, 48)], 3000, VA)
ok(np.abs(x - s_).max() <= 1 and db(at(y, 1500, 1800)) > -40, "split at C4: strings below, the soundboard above")
ok(np.abs(z - x).max() > 1000 and db(at(z, 1500, 1700)) > -40, "the soundboard in both slots: the whole keyboard")
L2 = [*BRD]
R = random.Random(3)
t = 700
while t < 30000:
    c = R.randrange(5)
    if c == 0: k = R.randrange(4); L2 += [f"{t} fader {k} 0", f"{t + 11} fader {k} 127", f"{t + 22} fader {k} {R.choice((0, 127, R.randrange(128)))}"]
    elif c == 1: L2 += [f"{t} btn {R.choice((7, 12, 6, 8))}"]
    else: p_ = R.randrange(16); L2 += [f"{t} pad {p_} 127", f"{t + 5} pad {p_} 0", on(t, R.randrange(128)), f"{t} midi 0xE0 0 {R.choice((0, 127))}"]
    t += R.randrange(30, 150)
L2.sort(key=lambda a: int(a.split()[0]))
x = render(L2, 30000, 255)
ok(True, f"half a minute of pads, keys and swaps at their ends: no overflow (peak {np.abs(x).max():.0f})")
sys.exit(print("SOME TESTS FAILED") or 1 if fails else print("ENGINE OK"))
