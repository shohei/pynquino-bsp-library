#!/bin/bash
# Compiles the C core with warnings as errors and links a test sketch. Run on a PYNQ board
# (v3.0), no sudo needed: bash test/build_check.sh [sketch.c [output.bin]]
set -euo pipefail
export PATH=$PATH:/opt/microblazeel-xilinx-elf/bin
S=$(cd "$(dirname "$0")/../pynquino_v1_0/src" && pwd); T=$(cd "$(dirname "$0")" && pwd)
R=${BSP_ROOT:-/usr/local/share/pynq-venv/lib/python3.10/site-packages/pynq/lib/arduino/bsp_iop_arduino}
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
F="-Os -mcpu=v11.0 -mlittle-endian -mxl-soft-mul -ffunction-sections -fdata-sections -Wall -Werror"
O=""
for f in itoa wiring wiring_digital wiring_analog wiring_shift wmain; do
    mb-gcc $F -I"$S/include" -isystem "$R/iop_arduino_mb/include" -c "$S/$f.c" -o "$B/$f.o"; O="$O $B/$f.o"
done
mb-gcc $F -I"$S/include" -isystem "$R/iop_arduino_mb/include" -c "${1:-$T/core_test.c}" -o "$B/t.o"
mb-gcc -mcpu=v11.0 -mlittle-endian -mxl-soft-mul -Wl,--no-relax -Wl,--gc-sections -Wl,-T,"$R/lscript.ld" \
    -L"$R/iop_arduino_mb/lib" "$B/t.o" $O -Wl,--start-group -lxil -lm -Wl,--end-group -o "$B/t.elf"
mb-size "$B/t.elf"
if [ $# -ge 2 ]; then mb-objcopy -O binary "$B/t.elf" "$2"; fi
echo OK
