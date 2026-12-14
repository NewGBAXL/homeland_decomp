#!/usr/bin/env python3
# od.py <unit> <symbol-prefix> [all]: rebuild one unit's object and print one function's
# match and its instructions side by side (left: original, right: ours). Lines that differ
# start with '*'; without "all" only those are printed.
# <unit> is the report.json unit name, e.g. alone/alone/CAbio or main/game/TFHSubstNodeMaterialEx.cpp.
import json, os, subprocess, sys, tempfile
unit, pre = sys.argv[1:3]
show_all = len(sys.argv) > 3
os.chdir(subprocess.run(['git', 'rev-parse', '--show-toplevel'], capture_output=True, text=True).stdout.strip())
mod, objdir, name = unit.split('/', 2)
r = subprocess.run(['ninja', 'build/GHEE91/src/%s/%s.o' % (objdir, name)], capture_output=True, text=True)
if r.returncode:
    print(r.stdout[-3000:])
    sys.exit(1)
out = tempfile.mkstemp(suffix='.json')[1]
subprocess.run(['build/tools/objdiff-cli', 'diff', '-c', 'functionRelocDiffs=none', '-p', '.', '-u', unit, '-o', out],
               capture_output=True)
d = json.load(open(out))
os.remove(out)
rs = {s['name']: s for s in d['right']['symbols'] if s.get('name')}
for s in d['left']['symbols']:
    n = s.get('name', '')
    if not n.startswith(pre) or 'instructions' not in s:
        continue
    print(n, s.get('match_percent'))
    o = rs.get(n, {})
    for i, (a, b) in enumerate(zip(s.get('instructions', []), o.get('instructions', []))):
        fa = a.get('instruction', {}).get('formatted')
        fb = b.get('instruction', {}).get('formatted')
        mark = '*' if (a.get('diff_kind') or b.get('diff_kind')) else ' '
        if show_all or mark == '*':
            print('%s%3d %-42s| %s' % (mark, i, fa, fb))
    break
