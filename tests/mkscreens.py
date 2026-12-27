#!/usr/bin/env python3
"""Make the pictures of examples/beach and examples/twopics:  mkscreens.py DIR

BEACH.RAW and FOREST, and SCREENS.RAW with both: 320 x 200 pixels each, one byte per
pixel, in the default palette. No pixel of the first picture is the same in the second.
"""
import os
import sys

W, H = 320, 200


def rgb(r, g, b):       # K2_RGB: each 0-5
    return 16 + 36 * r + 6 * g + b


def beach(x, y):
    if (x - 250) ** 2 + (y - 40) ** 2 < 24 ** 2:
        return rgb(5, 5, 0)
    if y < 100:
        return rgb(1, 3 + y // 50, 5)
    if y < 140:
        return rgb(0, 1 + (y // 5 + x // 40) % 2, 4)
    return rgb(5, 4, 2 + (x // 8 + y // 8) % 2)


def forest(x, y):
    if y >= 170:
        return rgb(2, 1, 0)
    at, tip = x % 64 - 32, 30 + 20 * (x // 64 % 2)
    if y > tip and abs(at) < (y - tip) * 28 // (150 - tip) and y < 150:
        return rgb(0, 2 + y // 10 % 2, 0)
    if abs(at) < 4 and y >= 150:
        return rgb(3, 1, 0)
    return rgb(0, 0, 1)


if len(sys.argv) != 2:
    sys.exit(__doc__)
one, two = (bytes(f(x, y) for y in range(H) for x in range(W)) for f in (beach, forest))
assert all(a != b for a, b in zip(one, two))
for name, data in ('BEACH.RAW', one), ('FOREST', two), ('SCREENS.RAW', one + two):
    with open(os.path.join(sys.argv[1], name), 'wb') as f:
        f.write(data)
