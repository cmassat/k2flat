#!/usr/bin/env python3
"""Press keys on a running K2 over USB:  keys.py [--port DEV] all | text STRING | ps2 HEX...

all: every key of the built-in keyboard, one after the other. text: types it, as the
built-in keyboard. ps2: raw bytes, as from a PS/2 keyboard. Uses FoenixMgr's debug port
($FOENIXMGR_SRC or ../FoenixMgr), which does not stop the program.
"""
import os
import sys
import time

here = os.path.dirname(os.path.abspath(__file__))
src = os.environ.get('FOENIXMGR_SRC', os.path.join(here, '../../FoenixMgr/FoenixMgr'))
os.environ.setdefault('FOENIXMGR', here)        # foenixmgr.ini
sys.path.insert(0, src)
import foenix       # noqa: E402
import keyboard     # noqa: E402

args = sys.argv[1:]
port = '/dev/ttyUSB2'
if args[:1] == ['--port']:
    port, args = args[1], args[2:]
if not args or args[0] not in ('all', 'text', 'ps2'):
    sys.exit(__doc__)


def snapshot(key):      # K2Key number, or None
    s = bytearray(b for row in range(8) for b in (row << 4, 0))
    if key is not None and key < 64:
        s[2 * (key >> 3) + 1] = 1 << (key & 7)
    elif key is not None:
        s[0 if key == 64 else 12] |= 1          # Down and Right are in the row headers
    return bytes(s)


k2 = foenix.FoenixDebugPort()
k2.open(port)
try:
    if args[0] == 'ps2':
        k2.inject_keyboard_scan_codes([int(a, 16) for a in args[1:]])
    else:
        shots = keyboard.encode_optical_text(args[1]) if args[0] == 'text' else [
            snapshot(k) for key in range(66) for k in (key, None)]
        for s in shots:
            k2.inject_optical_keyboard_snapshot(s)
            time.sleep(0.04)                    # the program takes one a frame
finally:
    k2.close()
