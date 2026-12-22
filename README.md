# Vintage37

Vintage keys for the **M-VAVE SMK-37 Elite**: a 1970s string ensemble in the spirit of the Solina, four pianos, three organs, a lead synth, a soundboard and a Mini Pops 7
rhythm machine, as firmware (it began as Popstrings). Two instruments are in the rack at a time. Built on [Dinghy](https://github.com/zvenson/dinghy). GPL-3.0.

**Hear it and see the controls:** <https://swamp82.github.io/Vintage37/>

**Status:** the strings are played on an SMK-37 Elite (the one with the newer UC25HQ80 flash chip). With every stop and
effect on, the drums running and a big chord held, the processor reached 44 % (before the drums had their own reverb).

## The instruments

Two slots, INSTRUMENT 1 and 2. On a slot's screen the buttons put an instrument in it, lit while it is in the rack:
**ARP** strings, **NOTE REPEAT** piano, **SCALE** lead, **CHORD** organ, **PATCH** soundboard, **PARA** mellotron (the
mellotron is still to come). The one already in this slot, pressed again: it goes, the slot is empty.
(From the Mini Pops or the mixer: into an empty slot first.)

**The keyboard** is split: instrument 1 below the split (C4 at first), instrument 2 from it up. The same instrument in
both slots, or one slot empty: it has the whole keyboard. At first the strings are alone.

**Pads 13-16 are the same on every screen**, coloured as the instrument in each slot: **13** instrument 1, **14**
instrument 2 (hold either and press a key: the split is there), **15** the Mini Pops (on its screen: A / B), **16** TAP.

### The strings

| Control | What it does |
| --- | --- |
| **Top pads** | CONTRABASS, CELLO, VIOLA, VIOLIN, TRUMPET, HORN, MODULATION (the ensemble), PHASER. Bright red: on |
| **Bottom pads** | 1: phaser COLOR. 2: envelope per key / SHARED. 3-4: presets 1-2 (`<` `>`: all six) |
| **Faders** | VOLUME BASS, CRESCENDO (attack), SUSTAIN (release), VOLUME |
| **Knobs** | K1 master level, K2 TUNE, K3 PHASER RATE, K4 TONE, K5 ensemble DEPTH, K6 ensemble SPEED, K7 REVERB, K8 SPLIT |
| **BT held + a preset pad** | store the panel in that preset |
| **`<` / `>`** | the previous / next preset |
| **FX** | VINTAGE: a deeper, wider, darker ensemble (lit: on; it switches MODULATION on too). A preset keeps it |
| **OCT- / OCT+** | the keyboard's octave; with GLOBE held: the MIDI channel |
| **GLOBE** | the processor's highest load since the last press |
| **Wheels, pedal** | pitch +-2 semitones, vibrato, sustain |

### The four screens

**FADER BANK** steps through them: MINI POPS, INSTRUMENT 1, INSTRUMENT 2, MIXER **SEQ**
goes straight to the Mini Pops and back. Each instrument's screen shows its slot's number.

**KNOB BANK** shows on the screen what K1–K8 and the faders do on the screen you are on. Press it again for the
pads, a third time to close; it closes by itself 5 seconds after the last press.

| Faders | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| **Strings** | VOLUME BASS | CRESCENDO | SUSTAIN | VOLUME |
| **Piano** | TONE | BELL | DECAY | TREMOLO |
| **Lead** | CUTOFF | RESONANCE | GLIDE | ECHO |
| **Soundboard** | PITCH | DECAY | FILTER (down: low-pass, up: high-pass) | LO-FI |
| **Mini Pops** | QUIJADA | GUIRO | TAMBOURINE | BALANCE (low - high) |
| **Mixer** | INSTRUMENT 1 | INSTRUMENT 2 | MINI POPS | ROOM (the reverb of the piano, soundboard and drums) |

On another screen a fader waits until it meets the value there, so nothing jumps; a blue line shows where it stands.

The mixer's knobs stay with the screen before it. `<` `>` and FX are the strings' wherever you are.

### The rhythm machine

Joakim Eriksson's Korg Mini Pops 7 engine from [fm1-dock](https://github.com/joakimeriksson/fm1-dock).

| Control | What it does |
| --- | --- |
| **PLAY** | start / stop (on every screen) |
| **SEQ** | straight to the Mini Pops, and back to the strings |
| **Pads 1-10** | the rhythms. Hold one and press another: both together |
| **Pads 11-12** | rhythm presets 1-2, with tempo, quijada, guiro and tambourine (BT held: store) |
| **Pad 15** | here: A / B, the other ten rhythms |
| **Pad 16** | TAP the tempo; it blinks on the beat |
| **Knobs** | K2 TEMPO, K3 volume, K4 reverb |

### The piano

Laid out as on a stage piano: a TYPE, four VARIATIONS of each, then the amp (BASS, TREBLE, DRIVE). Brighter the harder
you play, the damper when you let go; eight notes at a time.

| Control | What it does |
| --- | --- |
| **Pads 1-4** | the TYPE: RHODES (stereo tremolo), WURLITZER (its bark: harder, more; tremolo of the level), CLAVINET (pulse and pluck; WAH on fader 4), PIANO (two strings a key, hammer, low keys left) |
| **Pads 5-8** | its VARIATION. RHODES: STAGE, SUITCASE, DYNO, MELLOW. WURLITZER: 200A, MELLOW, BARK, 140B. CLAVINET: CLAV C, BRIGHT, MUTED, FUNK WAH. PIANO: GRAND, BRIGHT, UPRIGHT, MELLOW |
| **Faders** | TONE (CLAVINET: PICKUP), BELL / BARK / PLUCK / HAMMER, DECAY, TREMOLO / TREMOLO / WAH / DETUNE |
| **Knobs** | K2 TYPE, K3 VARIATION, K4 DRIVE, K5 BASS, K6 TREBLE, K7 SPEED (tremolo, wah), K8 VOLUME |

### The organ

The same layout. Twelve notes at a time, each the same wave built from the footages whenever they change.

| Control | What it does |
| --- | --- |
| **Pads 1-3** | the TYPE: HAMMOND (nine drawbars of sines, key click, percussion struck only from no key held, rotary speaker), VOX (16' 8' 4' and the IV mixture, flute or reed; vibrato), FARFISA (thin pulses and squares; vibrato) |
| **Pads 5-8** | its VARIATION. HAMMOND: JAZZ (888 with 3rd percussion), ROCK (driven), FULL, BALLAD. VOX: CLASSIC, FLUTE, FULL, GARAGE. FARFISA: COMPACT, FLUTE, TRUMPET, ALL TABS |
| **Pad 9** | HAMMOND: the rotary SLOW / FAST (it speeds up and slows down as a real one). VOX, FARFISA: VIBRATO on / off |
| **Faders** | the footages: 16' (with 5 1/3'), 8', 4' (with 2 2/3'), and above (HIGH, IV, 2'). A footage the variation leaves out comes in as you raise its fader |
| **Knobs** | K2 TYPE, K3 VARIATION, K4 DRIVE, K5 BASS, K6 TREBLE, K7 ROTARY / VIBRATO depth, K8 VOLUME |

### The lead synth

One note: two oscillators, noise, a 24 dB filter, glide, and a tape echo in time with the Mini Pops.

| Control | What it does |
| --- | --- |
| **Pads 1-8** | SOLO LEAD, WHISTLE, HOLLOW, BASS, FIFTHS, SWEEP, BUBBLES, LASER |
| **Pad 9** | WIND: wind and waves, on / off |
| **Pad 10** | the echo's time: 1/8, 1/8 dotted, 1/4, triplet |
| **Pads 11-12** | your own sounds (BT held: store) |
| **Knobs** | K2 the echo's REPEATS, K3 VOLUME, K4 ENVELOPE, K5 ATTACK, K6 RELEASE, K7 VIBRATO, K8 OCTAVE |

### The soundboard

Twelve sounds on pads 1-12, in the manner of an SP-404, made by oscillators and noise (no recordings): KICK, SNARE,
CLAP, HAT, TOM, 808 BOOM, ZAP, RISER; SIREN, HORN, STAB, VINYL (on until pressed again).
The keys play the last pad's sound, C4 as it is. K3: VOLUME.

### More

The strings: every key sounds, there is no voice limit. CONTRABASS and CELLO play one note, the lowest key below the split (C4 at
first). A preset recalls everything but TUNE and VOLUME; a fader takes over again when you move it. The panel and the
presets are saved by themselves, three seconds after the last sound.

**MIDI (USB):** notes (where the mixer sends them), bend, CC 1 vibrato, 7 volume, 64 pedal, program 1-6 presets; CC 70 bass volume, 73 crescendo,
72 sustain, 74 tone, 91 reverb, 93 depth, 94 speed, 95 phaser rate; CC 102-109 the eight stops, 110 COLOR, 111 SHARED,
112 VINTAGE (64 and up: on).

## Install

Custom firmware is at your own risk. **Make a full backup first** with
[SMK-37 Uploader](https://github.com/Swamp82/SKM37_Uploader), then install `vintage37-smk37-elite.fwsc` (from the
Actions page's latest build, or a release) with it, or with `python3 tools/fm1_install.py FILE`.

The keyboard shows up as the MIDI port "Vintage37 SMK". (Until 1.0.1 this was Strings-37. Its 1.0 called the port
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
