#!/usr/bin/env python3
# rmwfit.py <unit> [<unit> ...]: rewrites m2c's byte read-modify-writes
#   FIELD(p, u8 *, o) = (u8) (FIELD(p, u8 *, o) | c);
# (any integer field type; |, &, ^, + or -) as compound assignments
# (FIELD(p, u8 *, o) |= c;), one at a time, keeping
# each only if its function's objdiff score does not fall (greedy). GC/1.2.5
# compiles the two differently: the plain form can fold the address into an
# update load (lbzu), the compound form indexes the base like the original
# (AT_TCP_Close 98.1 -> 100%).
import re, subprocess, sys
from pathlib import Path

PAT = re.compile(r'FIELD\(([^,]+), (u8|s8|u16|s16|u32|s32) \*, ([^)]+)\) = (?:\((?:u8|s8|u16|s16|u32|s32)\) )?\(FIELD\(\1, \2 \*, \3\) (\||&|\^|\+|-) ([^;]+)\);')
FN = re.compile(r'^[A-Za-z_][\w \*]*?\b(\w+)\([^;]*\)\s*\{\s*$', re.M)


def score(unit, fn):
    out = subprocess.run(['python3', 'tools/codegen/odiff.py', 'main/avetcp/' + unit, fn],
                         capture_output=True, text=True).stdout
    m = re.search(r'match ([\d.]+)%', out)
    return float(m.group(1)) if m else -1.0


def build(unit):
    r = subprocess.run(['ninja', 'build/GHEE91/src/avetcp/%s.o' % unit], capture_output=True, text=True)
    return r.returncode == 0


def func_at(src, pos):
    best = None
    for m in FN.finditer(src):
        if m.start() > pos:
            break
        best = m.group(1)
    return best


for unit in sys.argv[1:]:
    path = Path('src/avetcp/%s.c' % unit)
    kept = tried = 0
    i = 0
    while True:
        src = path.read_text()
        ms = list(PAT.finditer(src))
        if i >= len(ms):
            break
        m = ms[i]
        fn = func_at(src, m.start())
        before = score(unit, fn)
        new = src[:m.start()] + 'FIELD(%s, %s *, %s) %s= %s;' % (m.group(1), m.group(2), m.group(3), m.group(4), m.group(5)) + src[m.end():]
        path.write_text(new)
        tried += 1
        ok = build(unit)
        after = score(unit, fn) if ok else -1.0
        if ok and after >= before:
            kept += 1
            print('%s %s: %.3f -> %.3f kept' % (unit, fn, before, after))
            # the kept one no longer matches PAT, so the same index is the next
        else:
            path.write_text(src)
            build(unit)
            i += 1
    print('%s: %d of %d kept' % (unit, kept, tried))
