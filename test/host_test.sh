#!/bin/bash
# Tests the logic of the C core on a PC: bash test/host_test.sh
set -euo pipefail
T=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
cp -r "$T/../pynquino_v1_0/src" "$B/src"
# These typedefs fit the MicroBlaze (32-bit long) but clash with <stdint.h> of a 64-bit PC.
sed -i.bak '/^typedef unsigned .*uint\(8\|16\|32\)_t;/d' "$B/src/include/wiring_constants.h"
cc -Wall -I"$T/stub" -I"$B/src/include" "$T/host_test.c" "$B"/src/wiring{,_digital,_analog}.c -o "$B/t"
"$B/t"
