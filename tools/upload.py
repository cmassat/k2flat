#!/usr/bin/env python3
"""Load a PGZ into a K2's RAM over USB and start it:  upload.py PORT FNXMGR.PY FILE.PGZ

One debug session, with one reset at the end. FoenixMgr's own --boot and --run-pgz are two:
after the first, the program still in RAM starts again, and the second stops it anywhere,
in the middle of a note or of a write to the SD card.
"""
import os
import sys

port, fnxmgr, name = sys.argv[1:]
os.environ.setdefault('FOENIXMGR', os.path.dirname(os.path.abspath(__file__)))  # foenixmgr.ini
sys.path.insert(0, os.path.dirname(os.path.abspath(fnxmgr)))
import constants    # noqa: E402
import foenix       # noqa: E402
import pgz          # noqa: E402

image = pgz.PGZBinFile()
image.open(name)
k2 = foenix.FoenixDebugPort()
k2.open(port)
try:
    k2.enter_debug()                                    # the CPU stops here
    k2.set_boot_source(constants.BOOT_SRC_RAM)
    for silent in (0x9F, 0xBF, 0xDF, 0xFF):             # what the last program left on:
        k2.write_block(0xF01608, bytes([silent]))       # PSG
    for sid in (0xF01400, 0xF01500):
        k2.write_block(sid, bytes(25))
    image.set_handler(k2.write_block)
    image.read_blocks()
    k2.exit_debug()                                     # reset: it starts
finally:
    k2.close()
