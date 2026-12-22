# Licensing

Vintage37 (it began as Vintage37), like Dinghy (the platform it is built on, <https://github.com/zvenson/dinghy>, commit 14cda7a), is free software under the GNU General Public License, version 3 only (`GPL-3.0-only`, full text in
`LICENSE`). You may use, study, change and share it. If you give someone a firmware built from it, give them its
complete source under the same licence too.

## Who made what

| | |
| --- | --- |
| The platform: `firmware/hal/`, `firmware/loader/`, `crt0.S`, `app.ld`, `firmware/src/` (`usb.c`, `ota.c`, `recovery.c`, `lcd.c`, `gfx.c`, `libc.c`, `bootguard.h`, `uac_fir.h`), `tools/` | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments ([Felucca](https://github.com/hugelton/Felucca)), with the changes of [SLOOP](https://github.com/isod89/sloop-fm1) (isod89) |
| The SMK-37 board layer: `firmware/hal/smk_input.h`, `fm1_flash_map.h`, the SMK-37 parts of `fm1_cc.h`, `fm1_flash.h`, `fm1_lcd_hw.h`, `lcd.c`, `ota.c`, `bootguard.h`, `firmware/loader/`, `tools/fm1pkg_make.py`, `tools/fm1_install.py`, `tools/build.py`; `firmware/src/smk_wheel.h`; `tests/ota_test.c`, `ldr_test.c`, `install_test.py`, `smk_wheel_test.c`, `smk_pkg_test.py` | Copyright (C) 2026 M. Geisler (genkigenki/makkuro), from [genkigenki/sloop-fm1](https://github.com/genkigenki/sloop-fm1) branch `smk37` (the reference port of the [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) kit) |
| The TRS MIDI IN `firmware/src/midi_uart.c` | Felucca's, as sloopDX carries it, with the ring read by content from Felucca [Salt] 0.9-salt14 by ChanceTheMaker (found by keremimo) |
| The update loader's screen: `firmware/loader/ldr_screen.c`, `tests/ldr_screen_test.c` | Copyright (C) 2026 zvenson (from OberVave, the Firmware Hub's look); the idea, a loader that draws, its 5 x 7 letters and the order of things from [Skiff](https://github.com/illuminus5/skiff) by illuminus5, GPL-3.0 |
| From OberVave: the storage (blobs, slots), `LCD_IDLE`, the SMK-37 wiring of `platform.c`, `store.h`, the pad event queue in `smk_input.h`, `tests/smk_flash_test.c`, `tests/run_tests.sh`, the CI workflow | Copyright (C) 2026 zvenson |
| From OberVave: `firmware/src/kit_midi.h` (its bend without a shift of a negative number: Vintage37) | Copyright (C) 2026 zvenson |
| The wiring `platform.c`, the host mode `tests/host.c`, `docs/RULES.md` | zvenson |
| Vintage37: `firmware/src/popstrings.c`, `str_engine.h`, `str_screen.h`, `tests/engine_test.py`, `tests/scripts/`, `tools/host_check.py`; the UC25HQ80 flash id in `fm1_flash_map.h` | Copyright (C) 2026 Swamp82, written with Claude |
| The idea of the divide-down engine's shape (twelve masters, the octaves by shifts) and of three taps under two three-phase sines | also in [Rick Wright](https://github.com/Swamp82/rick-wright-smk-37)'s STRINGS engine by Rodrigo Albano (GPL-3.0), read before this one was written; no code taken |

| The rhythm machine's engine `firmware/src/minipops/` (one line added: its balance filter comes to rest; from [fm1-dock](https://github.com/joakimeriksson/fm1-dock) 999d5fa, `modules/minipops/`); its tables come from his web engine, built from the Korg SR-95 service manual's levels and fitted to recordings | Copyright (C) 2026 Joakim Eriksson, GPL-3.0-only |
| Its panel `firmware/src/pops.h` | Copyright (C) 2026 Swamp82, written with Claude |

## Third-party material

| What | Licence | Where |
| --- | --- | --- |
| Terminus font 8x16 (ter-u16n), rendered into `firmware/gen/felucca_font.h` | SIL OFL 1.1 | `assets/fonts/Terminus-LICENSE.txt` |
| The name on the screen, drawn with Leckerli One (Gesine Todt) into `firmware/gen/str_logo.h` by `tools/make_logo.py` | SIL OFL 1.1 | `assets/fonts/LeckerliOne-LICENSE.txt` |
| JieLi AC79 SDK: `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` are read from your SDK checkout at build time and placed in the package; no SDK files are in this tree | Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments; "M-VAVE", "FM-1", "SMK-37" and "MKE-P37"
belong to their owners. "Solina", "Eminent", "ARP", "Behringer", "Korg" and "Mini Pops" belong to
theirs, and are used only to say what the sound is after. Vintage37 is not made or endorsed by any of them.

The web page (`docs/index.html`, its pictures and sound) is the project's own, under the same licence. Its logo font,
Leckerli One by Gesine Todt, is under the SIL Open Font License 1.1 (`docs/fonts/OFL.txt`).

The browser installer's scripts, `docs/install/fm1ota.js` and `docs/install/fm1pkg.js`, are Felucca's (Copyright (C) 2026
Leo Kuroshita (@kurogedelic), Hügelton Instruments; GPL-3.0-only), as OrGigs carries them, unchanged.
