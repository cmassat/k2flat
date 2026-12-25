#!/usr/bin/env python3
"""Join the driver ($2000) and ln65816's .pgz into one that starts in the driver."""
import sys

DRIVER = 0x2000


def u24(n):
    return n.to_bytes(3, 'little')


def main():
    if len(sys.argv) != 4:
        sys.exit('usage: mkpgz.py linked.pgz k2drv.bin program.pgz')
    d, driver = (open(p, 'rb').read() for p in sys.argv[1:3])
    if d[:1] != b'Z':
        sys.exit('mkpgz: the linker did not write a 24-bit PGZ')
    out, p = b'Z' + u24(DRIVER) + u24(len(driver)) + driver, 1
    while p < len(d):
        at, n = (int.from_bytes(d[p + k:p + k + 3], 'little') for k in (0, 3))
        data = d[p + 6:p + 6 + n]
        p += 6 + n
        if len(data) != n:
            sys.exit('mkpgz: the linked file is cut short')
        if n == 0 or at == 0xFFFC:      # the start, and the reset vector: not used
            continue
        if at < 0x4000 or 0xC000 <= at < 0x12000 or at + n > 0x200000:
            sys.exit(f'mkpgz: ${at:06X} cannot be loaded there')
        out += u24(at) + u24(n) + data
        print(f'  ${at:06X}-${at + n - 1:06X}  {n} bytes')
    open(sys.argv[3], 'wb').write(out + u24(DRIVER) + u24(0))


main()
