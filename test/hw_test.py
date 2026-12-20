"""Checks clock, delay and ADC of the C core on a board. Started by hw_test.sh."""
import sys
import time

from pynq.lib.arduino import Arduino
from pynq.overlays.base import BaseOverlay

mb = Arduino(BaseOverlay("base.bit").ARDUINO, sys.argv[1])


def sample():
    mb.write_blocking_command(1)
    t = time.monotonic()
    return (t, *(mb.read_mailbox(4 * i) for i in range(5)))


time.sleep(0.5)
a = sample()
time.sleep(100)  # two wraps of the 32-bit counter (42.9 s each)
b = sample()
host = b[0] - a[0]
us, ms = ((b[2] - a[2]) % 2**32) / 1e6, ((b[3] - a[3]) % 2**32) / 1e3
print(f"host {host:.3f} s, micros {us:.3f} s, millis {ms:.3f} s, loops {b[1] - a[1]}, "
      f"A0 {b[4]}, D7 {b[5]}")
ok = abs(us - host) < 0.05 and abs(ms - host) < 0.05 and b[1] > a[1] and 0 <= b[4] <= 1023
print("OK" if ok else "FAILED")
mb.reset()
sys.exit(not ok)
