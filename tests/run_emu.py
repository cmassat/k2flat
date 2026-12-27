#!/usr/bin/env python3
"""k2lib's emulator for k2flat programs. Same options: see ../../k2lib/tests/run_emu.py.

Its check for 6502 wraparound is off: that is about oscar64's code in bank 0."""
import importlib.util
import os

here = os.path.dirname(os.path.abspath(__file__))
path = os.path.join(os.environ.get('K2LIB', os.path.join(here, '../../k2lib')), 'tests/run_emu.py')
spec = importlib.util.spec_from_file_location('k2lib_run_emu', path)
emu = importlib.util.module_from_spec(spec)
spec.loader.exec_module(emu)
emu.check_wrap = lambda cpu, m: None


class Bus(emu.Bus):
    def __init__(self):
        super().__init__()
        self.io[0x16A1] = 0x40      # as on a K2: SID stereo is off until init_sid()


emu.Bus = Bus
raise SystemExit(emu.main())
