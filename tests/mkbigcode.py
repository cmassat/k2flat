#!/usr/bin/env python3
"""Write C with more than 64 KB of code, and the answer it must give: mkbigcode.py [FUNCTIONS]"""
import random
import sys

count = int(sys.argv[1]) if len(sys.argv) > 1 else 64

rng, x, body = random.Random(816), 1, []
for f in range(count):
    lines = []
    for _ in range(90):
        k, m = rng.randrange(1, 65536), rng.randrange(1, 65536)
        lines.append(f'\tt[x & 7] ^= x + {k}u; x = (x ^ {m}u) + t[{k & 7}];')
        body.append((k, m))
    print(f'__attribute__((noinline)) static unsigned f{f}(unsigned x, volatile unsigned * t)\n{{')
    print('\n'.join(lines) + '\n\treturn x;\n}')
t = [0] * 8
for k, m in body:
    t[x & 7] ^= (x + k) & 0xFFFF
    x = ((x ^ m) + t[k & 7]) & 0xFFFF
print('unsigned big_code(unsigned x)\n{\n\tvolatile unsigned t[8];\n\tfor (int i = 0; i < 8; i++)\n\t\tt[i] = 0;')
print('\n'.join(f'\tx = f{f}(x, t);' for f in range(count)) + '\n\treturn x;\n}')
print(f'extern const unsigned big_expect;\nconst unsigned big_expect = {x}u;')
