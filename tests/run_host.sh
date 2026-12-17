#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run Popstrings on this computer (tests/host.c): build/host/popstrings.wav and its screens.
#   tests/run_host.sh [script]        (default: tests/scripts/solina.txt; tests/host.c says what a line can do)
#   CC="python -m ziglang cc"         any C compiler (Windows: pip install ziglang)
# Overflows and bad shifts trap: the chip would carry on with a wrong number.
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
${CC:-cc} -O2 -Wall -Wno-unused-function -fsanitize=undefined ${TRAP:--fsanitize-undefined-trap-on-error} -DDINGHY_HOST \
    -DBOARD_SMK37=1 -DAPP_VER="\"${APP_VER:-dev}\"" -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
    -o build/host/popstrings.exe firmware/src/popstrings.c
rm -f build/host/popstrings-*.ppm
build/host/popstrings.exe build/host/popstrings "${1:-tests/scripts/solina.txt}"
