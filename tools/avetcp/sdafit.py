#!/usr/bin/env python3
# sdafit.py <unit> [<unit> ...]: gives unsized small-data externs
#   extern u8 lbl_804DXXXX[];
# their size from config/GHEE91/symbols.txt (as a u8/s32 array), one at a
# time, keeping each only if no function in the unit scores lower and one
# rises. An unsized extern array is addressed with lis/addi; a sized one in
# .sdata/.sbss gets r13-relative (sda21) addressing like the original, which
# also changes register use (popfromfifo 87.6 -> 100%).
import json, re, subprocess, sys
from pathlib import Path

sizes = {}
for l in open('config/GHEE91/symbols.txt'):
    m = re.match(r'^(lbl_804D[0-9A-F]{4}) = \.(sdata|sbss|sdata2|sbss2):0x[0-9A-F]+; // type:object size:0x([0-9A-F]+)', l)
    if m:
        sizes[m.group(1)] = int(m.group(3), 16)


def objscores(unit):
    r = subprocess.run(['ninja', 'build/GHEE91/src/avetcp/%s.o' % unit], capture_output=True, text=True)
    if r.returncode:
        return None
    nm = subprocess.run(['build/binutils/powerpc-eabi-nm', 'build/GHEE91/src/avetcp/%s.o' % unit],
                        capture_output=True, text=True).stdout
    first = next(l.split()[2] for l in nm.splitlines() if len(l.split()) == 3 and l.split()[1] in 'Tt')
    out = Path('build/codegen/sdafit.json')
    out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['build/tools/objdiff-cli', 'diff', '-p', '.', '-u', 'main/avetcp/' + unit, '-o', str(out), first],
                   capture_output=True)
    d = json.load(open(out))
    return {s['name']: s.get('match_percent', 0) for s in d['right']['symbols'] if s.get('kind') == 'SYMBOL_FUNCTION'}


for unit in sys.argv[1:]:
    path = Path('src/avetcp/%s.c' % unit)
    cands = [m for m in re.finditer(r'^extern (u8|s8) (lbl_804D[0-9A-F]{4})\[\];', path.read_text(), re.M) if m.group(2) in sizes]
    names = [(m.group(0), m.group(1), m.group(2)) for m in cands]
    if not names:
        print('%s: none' % unit)
        continue
    base = objscores(unit)
    kept = 0
    for line, ty, name in names:
        src = path.read_text()
        n = sizes[name]
        new = src.replace(line, 'extern %s %s[%d];' % (ty, name, n), 1)
        path.write_text(new)
        after = objscores(unit)
        if after is not None and all(after.get(k, 0) >= v for k, v in base.items()) and any(after[k] > base.get(k, 0) for k in after):
            kept += 1
            print('%s %s[%d]: %s' % (unit, name, n, ', '.join('%s %.1f->%.1f' % (k, base.get(k, 0), after[k]) for k in after if after[k] > base.get(k, 0))))
            base = after
        else:
            path.write_text(src)
    objscores(unit)
    print('%s: %d of %d kept' % (unit, kept, len(names)))
