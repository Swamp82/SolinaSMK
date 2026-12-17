#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Look at a host render: level, peak, stereo width and DC per time span, and the screens side by side.
   python3 tools/host_check.py OUT SPAN..      (OUT as given to the host program; a SPAN: 1000-3900, in ms)"""
import sys, wave
from pathlib import Path
import numpy as np
from PIL import Image

out = sys.argv[1]
w = wave.open(out + ".wav")
x = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2).astype(float)
for span in sys.argv[2:]:
    a, b = (int(v) * 441 // 10 for v in span.split("-"))
    s = x[a:b]
    rms = lambda v: 20 * np.log10(max(np.sqrt((v ** 2).mean()), 1e-3) / 32768)
    m, d = s.mean(1), (s[:, 0] - s[:, 1]) / 2
    f = np.abs(np.fft.rfft(m * np.hanning(len(m))))
    fr = np.fft.rfftfreq(len(m), 1 / 44100)
    print(f"{span:>12}  rms {rms(s):6.1f} dB  peak {np.abs(s).max():6.0f}  side {rms(d):6.1f} dB  dc {s.mean():6.1f}  "
          f"centroid {(f * fr).sum() / f.sum():5.0f} Hz  biggest step {np.abs(np.diff(s, axis=0)).max():6.0f}")
ims = [Image.open(p) for p in sorted(Path(out).parent.glob(Path(out).name + "-*.ppm"), key=lambda p: int(p.stem.split("-")[-1]))]
if ims:
    sheet = Image.new("RGB", (490 * len(ims), 480), "white")
    for i, im in enumerate(ims):
        sheet.paste(im.resize((480, 480), Image.NEAREST), (490 * i, 0))
    sheet.save(out + "-screens.png")
