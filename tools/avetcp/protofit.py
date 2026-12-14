#!/usr/bin/env python3
# protofit.py <unit> [<unit> ...]: replaces unprototyped declarations
#   s32 fn_X();
# with the real signature from fn_X's definition in src/avetcp/*.c, one at
# a time, keeping each only if no function in the unit scores lower (objdiff,
# whole unit). Unprototyped calls promote short arguments (an extsh/extsb
# before the call); with the prototype a raw s16 is passed as the original
# does (AT_IP6_PktSend/AT_IP6_PktMultiSend 93 -> 100%).
import json, re, subprocess, sys
from pathlib import Path

DEF = re.compile(r'^((?:static\s+)?[A-Za-z_][\w \*]*?\b(fn_[0-9A-F]{8}|[A-Za-z_]\w*)\s*\(([^;{)]*)\))\s*\{', re.M)
sigs = {}
for f in Path('src/avetcp').glob('*.c'):
    for m in DEF.finditer(f.read_text()):
        head, name, params = m.group(1), m.group(2), m.group(3)
        if head.startswith('static'):
            continue
        short_ret = re.match(r'(s16|u16|s8|u8)\b', head) is not None
        short_par = params.strip() not in ('', 'void') and re.search(r'\b(s16|u16|s8|u8|char|short)\b', params) is not None
        if not (short_ret or short_par):
            continue
        sigs[name] = ' '.join(head.split())


def scores(unit):
    out = subprocess.run(['python3', 'build/scratch/score.py', 'main/avetcp/' + unit, '-v'],
                         capture_output=True, text=True).stdout
    return {l.split()[1]: float(l.split()[0]) for l in out.splitlines()[1:] if len(l.split()) == 2}


def objscores(unit):
    # every function's objdiff score from one objdiff-cli run on the built object
    r = subprocess.run(['ninja', 'build/GHEE91/src/avetcp/%s.o' % unit], capture_output=True, text=True)
    if r.returncode:
        return None
    nm = subprocess.run(['build/binutils/powerpc-eabi-nm', 'build/GHEE91/src/avetcp/%s.o' % unit],
                        capture_output=True, text=True).stdout
    first = next(l.split()[2] for l in nm.splitlines() if len(l.split()) == 3 and l.split()[1] in 'Tt')
    out = Path('build/codegen/protofit.json')
    out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['build/tools/objdiff-cli', 'diff', '-p', '.', '-u', 'main/avetcp/' + unit, '-o', str(out), first],
                   capture_output=True)
    d = json.load(open(out))
    return {s['name']: s.get('match_percent', 0) for s in d['right']['symbols']
            if s.get('kind') == 'SYMBOL_FUNCTION'}


for unit in sys.argv[1:]:
    path = Path('src/avetcp/%s.c' % unit)
    src = path.read_text()
    cands = [(m.group(0), m.group(1)) for m in re.finditer(r'^[A-Za-z_][\w \*]*?\b(\w+)\(\);\s*$', src, re.M) if m.group(1) in sigs]
    if not cands:
        print('%s: none' % unit)
        continue
    base = objscores(unit)
    kept = 0
    for line, name in cands:
        src = path.read_text()
        new = src.replace(line, sigs[name] + ';', 1)
        path.write_text(new)
        after = objscores(unit)
        if after is not None and all(after.get(k, 0) >= v for k, v in base.items()) and after != base:
            kept += 1
            gained = [k for k in after if after[k] > base.get(k, 0)]
            print('%s %s: kept (%s)' % (unit, name, ', '.join('%s %.1f->%.1f' % (g, base.get(g, 0), after[g]) for g in gained)))
            base = after
        else:
            path.write_text(src)
    objscores(unit)
    print('%s: %d of %d kept' % (unit, kept, len(cands)))
