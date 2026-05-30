#!/usr/bin/env bash
# Resolve ESP32 crash addresses to file:line.
# Usage: ./decode_crash.sh 0x400d1234 0x400d5678 ...
set -euo pipefail

ELF=$(ls .pio/build/*/firmware.elf 2>/dev/null | head -n1)
if [[ -z "${ELF}" ]]; then
  echo "no firmware.elf found under .pio/build/ — build first" >&2
  exit 1
fi

ADDR2LINE=$(ls ~/.platformio/packages/toolchain-xtensa-esp32*/bin/xtensa-esp32*-elf-addr2line 2>/dev/null | head -n1)
if [[ -z "${ADDR2LINE}" ]]; then
  echo "addr2line not found in ~/.platformio/packages/toolchain-xtensa-esp32*" >&2
  exit 1
fi

"${ADDR2LINE}" -pfiaC -e "${ELF}" "$@"
