#!/usr/bin/env python3
"""near.py [--min P] [--max-lines N] [-j N] <unit-regex>

Lists the non-exact functions at P% or more (default 96) whose code has the same length as the
original and differs in at most N instructions (default 6), closest first, with those
instructions (original | ours). These are the cheapest ones to finish: a type width, an argument
order or a declaration order. Needs a built tree; nothing is compiled. A function built into
several modules from one source is listed once.

    python3 tools/permuter/near.py main/avetcp/
"""
import argparse, json, os, re, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore, regdiag


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', help='regex matched against report.json unit names')
    ap.add_argument('--min', type=float, default=96.0)
    ap.add_argument('--max-lines', type=int, default=6)
    ap.add_argument('-j', type=int, default=4)
    a = ap.parse_args()
    cfg = {u['name']: u for u in pscore._objdiff_units()}
    todo, seen = [], set()
    for unit, fs in pscore.report().items():
        c = cfg.get(unit, {})
        if not re.search(a.unit, unit) or not c.get('base_path') or not c.get('target_path'):
            continue
        src = pscore.real_source((c.get('metadata') or {}).get('source_path') or unit)
        for fn, pct in fs.items():
            if a.min <= pct < 100 and (src, fn) not in seen:
                seen.add((src, fn))
                todo.append((unit, fn, pct, c))

    def diff(x):
        c = x[3]
        t = regdiag.disasm(os.path.join(pscore.ROOT, c['target_path']), x[1])
        o = regdiag.disasm(os.path.join(pscore.ROOT, c['base_path']), x[1])
        if not t or len(t) != len(o):
            return x, []
        return x, [(p, q) for p, q in zip(t, o) if p != q]

    with ThreadPoolExecutor(a.j) as ex:
        res = [r for r in ex.map(diff, todo) if 0 < len(r[1]) <= a.max_lines]
    for (unit, fn, pct, _), d in sorted(res, key=lambda r: (len(r[1]), -r[0][2])):
        print('## %s %s %.2f' % (unit, fn, pct))
        for p, q in d:
            print('   %4x  %-30s | %s' % (p[0], '%s %s' % p[1:], '%s %s' % q[1:]))
    print('%d checked, %d near' % (len(todo), len(res)))


if __name__ == '__main__':
    main()
