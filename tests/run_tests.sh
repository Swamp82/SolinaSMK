#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Vintage37's tests (no hardware), after BOARD=smk37 MODEL=elite sh build.sh:   sh tests/run_tests.sh
# The instrument on this computer, then Dinghy's checks of what could hurt a keyboard: the flash map, the update
# path (ota.c, the loader, tools/fm1_install.py) and the package.
set -e
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"   # (fm1pkg_make.py: the SDK files of a package)
cd "$(dirname "$0")/.."
OUT=build/host
mkdir -p "$OUT"
HCC="${CC:-cc} -O1 -Wall -Wno-unused-function -DBOARD_SMK37=1"
APP=build/popstrings.bin; LDR=build/loader/ota.bin
fail=0
run() { echo "== $1"; shift; "$@" || fail=1; }
[ -f "$APP" ] || { echo "run BOARD=smk37 MODEL=elite sh build.sh first"; exit 1; }

run "the instrument: plays a script, draws its screens" sh tests/run_host.sh
run "the rhythm machine: its screen, pads and buttons" sh tests/run_host.sh tests/scripts/pops.txt
run "the four fronts: their faders" sh tests/run_host.sh tests/scripts/pages.txt
run "the rack: piano, soundboard, the keys split" sh tests/run_host.sh tests/scripts/rack.txt
$HCC -DDINGHY_HOST -DAPP_VER="\"test\"" -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$OUT/pops_store_test" tests/pops_store_test.c
run "the lead synth" sh tests/run_host.sh tests/scripts/lead.txt
run "KNOB BANK: the knobs, then the pads, on the screen" sh tests/run_host.sh tests/scripts/help.txt
run "what is kept, faders that wait, where the keys go" "$OUT/pops_store_test"
run "the engine: tuning, aliasing, bass, envelopes, levels, silence" python3 tests/engine_test.py "$OUT/popstrings.exe"

$HCC -Ifirmware/hal -o "$OUT/smk_flash_test" tests/smk_flash_test.c
run "flash map: the store only; never the head, calibration, resources, key_mac" "$OUT/smk_flash_test"
$HCC -o "$OUT/smk_wheel_test" tests/smk_wheel_test.c
run "pitch wheel: back to 0 at rest" "$OUT/smk_wheel_test"

head -c 60000 "$APP" > "$OUT/old_app.bin"
python3 tools/fm1pkg_make.py --board smk37 "$APP" "$LDR" "$OUT/smk_new.fwsc" >/dev/null
python3 tools/fm1pkg_make.py --board smk37 "$OUT/old_app.bin" "$LDR" "$OUT/smk_old.fwsc" >/dev/null
run "package layout" python3 tests/smk_pkg_test.py "$OUT/smk_new.fwsc" "SMK-37 Pro_900"
$HCC -DT_MODEL=1 -o "$OUT/ota_test_elite" tests/ota_test.c
run "M-UPGRADE entry, SMK-37 Elite" "$OUT/ota_test_elite" "$OUT/smk_new.fwsc"
$HCC -o "$OUT/ldr_test_smk" tests/ldr_test.c
run "update loader: the app area only, protected ranges untouched" "$OUT/ldr_test_smk" "$OUT/smk_old.fwsc" "$OUT/smk_new.fwsc"
run "update loader and app take the UC25HQ80 flash (0xB36014)" grep -q "0xEB6014u || (id) == 0x856014u || (id) == 0xB36014u" firmware/hal/fm1_flash_map.h
for f in build/vintage37*-smk37-elite.fwsc; do
    v=$(echo "$f" | sed -n 's/.*vintage37-[0-9]\.\([0-9]\).*/\1/p')
    run "package $f: layout, identity SMK-37 Elite_96${v:-0}, the loader marker" python3 tests/smk_pkg_test.py "$f" "SMK-37 Elite_96${v:-0}"
done
run "installer: install, resume, the model check" python3 tests/install_test.py

[ "$fail" = 0 ] && echo "ALL TESTS PASSED" || echo "SOME TESTS FAILED"
exit "$fail"
