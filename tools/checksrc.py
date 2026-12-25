#!/usr/bin/env python3
"""Refuse C that Calypsi 5.10 to 5.19 compiles wrongly: a local array with exactly one
initializer, like  char name[32] = {0};  sets the first element and leaves the rest as
they were. {} and {0, 0} are right, and so is anything static or outside a function."""
import re
import sys

TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
ARRAY = re.compile(r'(\w+)\s*\[\s*[^\]\s][^\]]*\]\s*=\s*(\{\s*[^,{}]+?\s*\}|"")')


def blank(m):
    s = m[0]
    if s[0] == '/':
        return re.sub(r'[^\n]', ' ', s)
    return s if s == '""' else s[0] + '_' * (len(s) - 2) + s[-1]


bad = 0
for path in sys.argv[1:]:
    text = TOKEN.sub(blank, open(path, encoding='utf-8', errors='replace').read())
    for m in ARRAY.finditer(text):
        before = text[:m.start()]
        statement = re.split(r'[;{}]', before)[-1]
        if before.count('{') > before.count('}') and not re.search(r'\bstatic\b', statement):
            bad += 1
            print(f'{path}:{before.count(chr(10)) + 1}: Calypsi would set only {m[1]}[0] here. '
                  'Write {} or {0, 0}, or make it static.', file=sys.stderr)
sys.exit(bool(bad))
