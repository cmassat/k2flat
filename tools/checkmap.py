#!/usr/bin/env python3
"""Stop the build if any code or switch table lies across a bank boundary."""
import re
import sys

found = re.findall(r"^(\S+)[^\n]*in section '(\S+)'\s+placed at address ([0-9a-f]+)-([0-9a-f]+)",
                   open(sys.argv[1]).read(), re.M)
if not any(section == 'farcode' for _, section, _, _ in found):
    sys.exit('checkmap: no code found in the map; has its format changed?')
bad = [f for f in found if f[1] in ('farcode', 'code', 'switch', 'drvcode') and f[2][:-4] != f[3][:-4]]
for name, _, a, b in bad:
    print(f'checkmap: {name} crosses a bank: ${a}-${b}', file=sys.stderr)
sys.exit(bool(bad))
