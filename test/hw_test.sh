#!/bin/bash
# Runs the C core on a PYNQ-Z1 for about 2 minutes. Loads the base overlay, so it stops
# whatever uses the FPGA: sudo bash test/hw_test.sh
set -euo pipefail
export XILINX_XRT=/usr
T=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
bash "$T/build_check.sh" "$T/hw_test.c" "$B/hw_test.bin"
PY=/usr/local/share/pynq-venv/bin/python3
"$PY" "$T/hw_test.py" "$B/hw_test.bin"
