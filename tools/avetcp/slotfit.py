#!/usr/bin/env python3
# slotfit.py <unit> <fn> [<fn> ...]: for each function, search orders of its
# leading local declarations plus up to two frame fillers (s16/s32), keeping
# the best objdiff score (only if strictly better than the start).
#
# GC/1.2.5 gives every named local its own stack slot, and the slot order
# does not simply follow declaration order, so when a function differs only
# in its frame size or in where its address-taken locals sit, a small search
# over declaration orders and fillers finds the original's layout
# (createEndOfListTag: `u16 t; u16 n; s16 f; s32 f;`). Only the declaration block
# (the lines between the opening brace and the first blank line) changes.
# Searches all orders for up to 5 declarations (with fillers), else only
# filler placements.
import itertools, re, subprocess, sys
from pathlib import Path

unit, fns = sys.argv[1], sys.argv[2:]
path = Path('src/avetcp/%s.c' % unit)
obj = 'build/GHEE91/src/avetcp/%s.o' % unit


def score(fn):
    out = subprocess.run('ninja %s >/dev/null 2>&1 && python3 tools/codegen/odiff.py main/avetcp/%s %s 2>/dev/null | head -1'
                         % (obj, unit, fn), shell=True, capture_output=True, text=True).stdout
    m = re.search(r'match ([\d.]+)%', out)
    return float(m.group(1)) if m else -1.0


def decl_block(src, fn):
    m = re.search(r'^[^\n;]*\b%s\s*\([^;{]*\)\s*\{\n' % re.escape(fn), src, re.M)
    if not m:
        return None
    i = m.end()
    j = src.find('\n\n', i)
    if j < 0:
        return None
    lines = src[i:j].split('\n')
    # the leading run of plain declarations (no initializers, no statements);
    # anything after it stays in place
    pat = re.compile(r'^\s+[A-Za-z_][\w\s\*]*\s\**\w+(\[[^\]]+\])?(\s*=\s*[^;]*)?;\s*(/\*.*\*/)?$')
    def plain(l):
        if not pat.match(l) or l.strip().startswith('return'):
            return False
        init = l.split('=', 1)[1] if '=' in l else ''
        return not re.search(r'\w\s*\(', init)  # no calls (casts are fine)
    n = 0
    while n < len(lines) and plain(lines[n]):
        n += 1
    if n == 0:
        return None
    j = i + len('\n'.join(lines[:n]))
    return i, j, lines[:n]


FILL = ['    s16 sfill0;', '    s32 sfill1;']

for fn in fns:
    src = path.read_text()
    blk = decl_block(src, fn)
    if not blk:
        print('%s: no plain declaration block, skipped' % fn)
        continue
    i, j, lines = blk
    start = score(fn)
    best = (start, lines)
    cands = []
    fills = [[], [FILL[0]], [FILL[1]], [FILL[0], FILL[1]]]
    for fl in fills:
        items = lines + fl
        if len(items) <= 5:
            cands += [list(p) for p in itertools.permutations(items)]
        else:
            for pos in itertools.combinations_with_replacement(range(len(lines) + 1), len(fl)):
                l = list(lines)
                for k, f in sorted(zip(pos, fl), reverse=True):
                    l.insert(k, f)
                cands.append(l)
    seen = set()
    for c in cands:
        key = tuple(c)
        if key in seen:
            continue
        seen.add(key)
        path.write_text(src[:i] + '\n'.join(c) + src[j:])
        sc = score(fn)
        if sc > best[0]:
            best = (sc, c)
            if sc >= 100.0:
                break
    path.write_text(src[:i] + '\n'.join(best[1]) + src[j:])
    score(fn)
    print('%s %.3f -> %.3f%s' % (fn, start, best[0], '' if best[0] > start else ' (unchanged)'))
