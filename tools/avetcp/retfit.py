#!/usr/bin/env python3
# retfit.py <unit> [<unit> ...]: tries s16 for each s32-returning function the
# unit defines (its definition and the unit's own prototypes), keeping each
# only if no function in the unit scores lower and one rises. GC/1.2.5 leaves
# sign-extending a short return to the caller, so a function the original
# compiled without an extsh before its return returns s16 (AT_IP_IsBroadcast,
# AT_IP_IsAnyAddress 91.7/92.3 -> 100%). Callers in other units keep their own
# declarations, so only this unit changes.
import json, re, subprocess, sys
from pathlib import Path


def objscores(unit):
    r = subprocess.run(['ninja', 'build/GHEE91/src/avetcp/%s.o' % unit], capture_output=True, text=True)
    if r.returncode:
        return None
    nm = subprocess.run(['build/binutils/powerpc-eabi-nm', 'build/GHEE91/src/avetcp/%s.o' % unit],
                        capture_output=True, text=True).stdout
    first = next(l.split()[2] for l in nm.splitlines() if len(l.split()) == 3 and l.split()[1] in 'Tt')
    out = Path('build/codegen/retfit.json')
    out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['build/tools/objdiff-cli', 'diff', '-p', '.', '-u', 'main/avetcp/' + unit, '-o', str(out), first],
                   capture_output=True)
    d = json.load(open(out))
    return {s['name']: s.get('match_percent', 0) for s in d['right']['symbols'] if s.get('kind') == 'SYMBOL_FUNCTION'}


for unit in sys.argv[1:]:
    path = Path('src/avetcp/%s.c' % unit)
    names = re.findall(r'^s32 (\w+)\([^;{]*\)\s*\{', path.read_text(), re.M)
    base = objscores(unit)
    if base is None:
        print('%s: does not build' % unit)
        continue
    kept = 0
    for name in names:
        src = path.read_text()
        new = re.sub(r'^s32 (%s\()' % re.escape(name), r's16 \1', src, flags=re.M)
        if new == src:
            continue
        path.write_text(new)
        after = objscores(unit)
        if after is not None and all(after.get(k, 0) >= v for k, v in base.items()) and any(after[k] > base.get(k, 0) for k in after):
            kept += 1
            print('%s %s: s16 (%s)' % (unit, name, ', '.join('%s %.1f->%.1f' % (k, base.get(k, 0), after[k]) for k in after if after[k] > base.get(k, 0))))
            base = after
        else:
            path.write_text(src)
    objscores(unit)
    print('%s: %d kept' % (unit, kept))
