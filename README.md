# Popstrings

A 1970s string ensemble, in the spirit of the Solina, and a Mini Pops 7 rhythm machine beside it, as firmware for the
**M-VAVE SMK-37 Elite**. Built on [Dinghy](https://github.com/zvenson/dinghy). GPL-3.0.

**Status:** the strings are played on an SMK-37 Elite (the one with the newer UC25HQ80 flash chip). With every stop and
effect on, the drums running and a big chord held, the processor reached 44 % (before the drums had their own reverb).

## The panel

| Control | What it does |
| --- | --- |
| **Top pads** | CONTRABASS, CELLO, VIOLA, VIOLIN, TRUMPET, HORN, MODULATION (the ensemble), PHASER. Bright red: on |
| **Bottom pads** | 1: phaser COLOR. 2: envelope per key / SHARED. 3-8: presets 1-6 |
| **Faders** | VOLUME BASS, CRESCENDO (attack), SUSTAIN (release), VOLUME |
| **Knobs** | K1 master level, K2 TUNE, K3 PHASER RATE, K4 TONE, K5 ensemble DEPTH, K6 ensemble SPEED, K7 REVERB, K8 SPLIT |
| **BT held + a preset pad** | store the panel in that preset |
| **`<` / `>`** | the previous / next preset |
| **FX** | VINTAGE: a deeper, wider, darker ensemble (lit: on; it switches MODULATION on too). A preset keeps it |
| **OCT- / OCT+** | the keyboard's octave; with GLOBE held: the MIDI channel |
| **GLOBE** | the processor's highest load since the last press |
| **Wheels, pedal** | pitch +-2 semitones, vibrato, sustain |

### The four screens

**FADER BANK** steps through them: the strings, the Mini Pops, the lead synth, the mixer. `<` `>` and FX stay with
the strings on all four.

| Faders | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| **Popstrings** | VOLUME BASS | CRESCENDO | SUSTAIN | VOLUME |
| **Mini Pops** | QUIJADA | GUIRO | TAMBOURINE | BALANCE (low - high) |
| **Lead** | CUTOFF | RESONANCE | GLIDE | ECHO |
| **Mixer** | STRINGS | MINI POPS | strings' REVERB | LEAD |

On another screen a fader waits until it meets the value there, so nothing jumps; a blue line shows where it stands.

### The rhythm machine

Joakim Eriksson's Korg Mini Pops 7 engine from [fm1-dock](https://github.com/joakimeriksson/fm1-dock).

| Control | What it does |
| --- | --- |
| **PLAY** | start / stop (on every screen) |
| **SEQ** | straight to the Mini Pops, and back to the strings |
| **Pads 1-10** | the rhythms. Hold one and press another: both together |
| **Pads 11-14** | rhythm presets 1-4, with tempo, quijada, guiro and tambourine (BT held: store) |
| **Pad 15** | A / B: the other ten rhythms |
| **Pad 16** | TAP the tempo; it blinks on the beat |
| **Knobs** | K2 TEMPO, K3 volume, K4 reverb |

### The lead synth

One note over the strings: two oscillators, noise, a 24 dB filter, glide, and a tape echo in time with the Mini Pops.
Off until you pick a sound; then the keyboard is split.

| Control | What it does |
| --- | --- |
| **Pads 1-8** | SOLO LEAD, WHISTLE, HOLLOW, BASS, FIFTHS, SWEEP, BUBBLES, LASER |
| **Pad 9** | WIND: wind and waves, on / off |
| **Pad 10** | the echo's time: 1/8, 1/8 dotted, 1/4, triplet |
| **Pads 11-14** | your own sounds (BT held: store) |
| **Pad 15** | the keys: SPLIT (lead from the split up), LAYER (strings and lead, the highest key leads), LEAD ALONE, LEAD OFF |
| **Pad 16** | TAP the tempo |
| **Knobs** | K2 the echo's REPEATS, K3 VOLUME, K4 ENVELOPE, K5 ATTACK, K6 RELEASE, K7 VIBRATO, K8 SPLIT |
| **Wheels** | bend and vibrato go to the lead while it is on |

The mixer leaves the pads and knobs as they were on the screen before it.

### More

Every key sounds, there is no voice limit. CONTRABASS and CELLO play one note, the lowest key below the split (C4 at
first). A preset recalls everything but TUNE and VOLUME; a fader takes over again when you move it. The panel and the
presets are saved by themselves, three seconds after the last sound.

**MIDI (USB):** notes, bend, CC 1 vibrato, 7 volume, 64 pedal, program 1-6 presets; CC 70 bass volume, 73 crescendo,
72 sustain, 74 tone, 91 reverb, 93 depth, 94 speed, 95 phaser rate; CC 102-109 the eight stops, 110 COLOR, 111 SHARED,
112 VINTAGE (64 and up: on).

## Install

Custom firmware is at your own risk. **Make a full backup first** with
[SMK-37 Uploader](https://github.com/Swamp82/SKM37_Uploader), then install `popstrings-smk37-elite.fwsc` (from the
Actions page's latest build, or a release) with it, or with `python3 tools/fm1_install.py FILE`.

The keyboard shows up as the MIDI port "Popstrings SMK". (Until 1.0.1 this was Strings-37. Its 1.0 called the port
"Strings-37", which most installers do not recognise: update from 1.0 with `python3 tools/fm1_install.py FILE`.)

The way back: M-VAVE's updater with the Elite's own package. Never write an Uploader backup to the chip as it is: its
firmware part is decrypted, the chip stores it encrypted. If the keyboard does not start, hold **OCT-** while
switching it on (USB rescue). The first start clears the settings another firmware stored; the factory calibration is
never touched. Elites with the newer UC25HQ80 flash chip are supported.

## Build

On Linux: `tools/get_toolchain.sh`, the [AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) (tag
`AC79NN_SDK_V1.2.1_2023-12-13`) in `~/fw-AC79_AIoT_SDK`, then `BOARD=smk37 MODEL=elite sh build.sh`. GitHub Actions does
this on every push.

Hear and see it without a keyboard, on any system with a C compiler: `sh tests/run_host.sh` writes
`build/host/popstrings.wav`. On Windows, in Git Bash, after `pip install ziglang numpy pillow`:

```sh
CC="python -m ziglang cc" TRAP=-fsanitize-trap=undefined sh tests/run_host.sh
python tests/engine_test.py build/host/popstrings.exe
```

The sound is `firmware/src/str_engine.h`, the panel `popstrings.c`, the screen `str_screen.h`. The chip's rules are in
[docs/RULES.md](docs/RULES.md). Who made what: [LICENSING.md](LICENSING.md).
