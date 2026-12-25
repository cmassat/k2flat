#!/bin/sh
set -eu
# Print the text screen of the real K2, read over USB:  tools/screen.sh [/dev/ttyUSBn]
# The CPU is stopped while it is read, and goes on afterwards.
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
port=${1:-${K2_PORT:-/dev/ttyUSB2}}
fnx=${FNXMGR:-$root/../FoenixMgr/FoenixMgr/fnxmgr.py}
export FOENIXMGR="$root/tools"
fnx() { timeout 10 python3 "$fnx" --port "$port" "$@"; }
dir=$(mktemp -d); cd "$dir"         # FoenixMgr leaves a file here while the CPU is stopped
trap 'fnx --start >/dev/null || true; rm -rf "$dir"' EXIT
trap 'exit 1' INT TERM
fnx --stop >/dev/null
for part in 0 4 8 C 10 14 18 1C 20 24; do       # 1 KB at a time: all at once never ends
    fnx --dump "$(printf '10%02X00' "0x$part")" --count 400
done >dump
python3 - dump <<'P'
import re, sys
b = b''.join(bytes.fromhex(m[1] + m[2]) for m in re.finditer(r'^[0-9A-F]{6}: ([0-9A-F]{16}) ([0-9A-F]{16})', open(sys.argv[1]).read(), re.M))
rows = [''.join(chr(c) if 32 <= c < 127 else '?' for c in b[r:r + 160:2]).rstrip() for r in range(0, 9600, 160)]
print('\n'.join(rows).rstrip())
P
