#!/usr/bin/env python3
"""declfit.py <unit> <symbol> [--perm N] [--dry]: fit a function's declaration order.

Saved registers (r23-r31) are handed out in declaration order, so a
near-miss that differs only by a permutation of saved registers can be
closed by reordering the function's leading plain declarations.

<unit> is an objdiff unit name: main/game/draw_2d.cpp,
server/server/MIRingGameComment, main/avetcp/dns, alone/alone/X ...
<symbol> is our object's symbol (mangled for C++), as odiff.py takes it.

Default mode hill-climbs by pairwise swaps (any number of declarations);
--perm N tries every order of the last N (default 5) declarations.
The source edited is the unit's .c/.cpp, or the shared source a wrapper
includes (`#include "shared/X.cpp"`). Scoring uses the given unit only;
for shared sources, check every module that builds it afterwards
(report.json). Keeps the best order found; prints "<sym> before -> after".
"""
import itertools, re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
args = [a for a in sys.argv[1:] if not a.startswith('--')]
unit, sym = args[0], args[1]
perm = None
if '--perm' in sys.argv:
    i = sys.argv.index('--perm')
    perm = int(sys.argv[i + 1]) if i + 1 < len(sys.argv) and sys.argv[i + 1].isdigit() else 5
dry = '--dry' in sys.argv

rel = unit.split('/', 1)[1]  # game/unk_X, server/X, avetcp/dns, alone/X
obj = ROOT / 'build/GHEE91/src' / (rel + '.o')
src = None
for ext in ('.cpp', '.c'):
    if (ROOT / 'src' / (rel + ext)).exists():
        src = ROOT / 'src' / (rel + ext)
if src is None:
    cm = re.search(r'Object\(\w+, "' + re.escape(rel) + r'\.(?:cpp|c)", source="([^"]+)"', (ROOT / 'configure.py').read_text())
    if cm:
        src = ROOT / 'src' / cm.group(1)
if src is None:
    sys.exit(f'{sym} nosrc')
m = re.search(r'#include "(shared/[^"]+\.(?:cpp|c|inc))"', src.read_text())
if m and len(src.read_text().strip().splitlines()) <= 4:
    src = ROOT / 'src' / m.group(1)


def names(sym):
    """Candidate source spellings of a symbol's definition."""
    if not re.search(r'__\w', sym) or sym.startswith('fn_') or sym.startswith('__'):
        if sym.startswith('__ct__') or sym.startswith('__dt__'):
            pass
        else:
            return [re.escape(sym)]
    s = sym
    ctor = dtor = False
    if s.startswith('__ct__'):
        ctor, s = True, s[6:]
    elif s.startswith('__dt__'):
        dtor, s = True, s[6:]
    else:
        base, s = s.split('__', 1)
    cls = None
    if s and s[0].isdigit():
        n = re.match(r'(\d+)', s).group(1)
        cls = s[len(n):len(n) + int(n)]
    elif s.startswith('Q'):
        # Q2 3Foo 3Bar: take the innermost class
        k = int(s[1]); t = s[2:]; parts = []
        for _ in range(k):
            n = re.match(r'(\d+)', t).group(1); parts.append(t[len(n):len(n) + int(n)]); t = t[len(n) + int(n):]
        cls = '::'.join(parts)
    if ctor or dtor:
        last = cls.split('::')[-1] if cls else ''
        return [re.escape(f'{cls}::{"~" if dtor else ""}{last}')]
    if cls:
        return [re.escape(f'{cls}::{base}')]
    return [re.escape(base)]


text = open(src, newline='').read()  # keep the file's line endings
NL = '\r\n' if '\r\n' in text else '\n'
defm = None
for n in names(sym):
    for mm in re.finditer(r'\n[^\n;]*\b' + n + r'\s*\([^;{]*\)\s*(?:const\s*)?\{\r?\n', text):
        defm = mm
        break
    if defm:
        break
if not defm:
    sys.exit(f'{sym} nodef')
i = defm.end()
DECL = re.compile(r'    (?:(?:const|volatile|unsigned|signed|struct|class|register)\s+)*[A-Za-z_][\w:<>]*(?:\s+[A-Za-z_][\w:<>]*)?'
                  r'[\s*&]+\w+(\[[^\]]*\])?( = [^;]*)?;\r?\n$')
lines = []
k = i
while True:
    e = text.find('\n', k)  # lines end in NL; keep \r with them
    if e < 0:
        break
    l = text[k:e + 1]
    head = l.split('=')[0]
    init = l.split('=', 1)[1] if '=' in l else ''
    calls = re.search(r'[A-Za-z_]\w*\s*\(', init)  # a call in the initializer: reordering could change behaviour
    if DECL.match(l) and '(' not in head and not calls and 'return' not in l and 'goto' not in l and not l.strip().startswith('static'):
        lines.append(l); k = e + 1
    else:
        break
block = ''.join(lines)
if len(lines) < 2:
    sys.exit(f'{sym} skip ({len(lines)} decls)')


def score():
    if subprocess.run(['ninja', str(obj.relative_to(ROOT))], cwd=ROOT, capture_output=True).returncode:
        return 0.0
    o = subprocess.run(['python3', 'tools/codegen/odiff.py', unit, sym], cwd=ROOT, capture_output=True, text=True).stdout
    mm = re.search(r'match ([\d.]+)', o)
    return float(mm.group(1)) if mm else 0.0


def put(order):
    with open(src, 'w', newline='') as fh:
        fh.write(text[:i] + ''.join(order) + text[i + len(block):])


b0 = score()
if dry:
    print(sym, b0, f'{len(lines)} decls in {src.relative_to(ROOT)}'); sys.exit()
best, bs = list(lines), b0
try:
    if perm is not None:
        nf = max(0, len(lines) - perm)
        fixed, free = lines[:nf], lines[nf:]
        for p in itertools.permutations(free):
            put(fixed + list(p)); x = score()
            if x > bs + 1e-9:
                best, bs = fixed + list(p), x
            if bs >= 100:
                break
    else:
        cur = list(lines)
        improved = True
        while improved and bs < 100:
            improved = False
            for a in range(len(cur)):
                for b in range(a + 1, len(cur)):
                    t = list(cur); t[a], t[b] = t[b], t[a]
                    put(t); x = score()
                    if x > bs + 1e-9:
                        cur, best, bs, improved = t, t, x, True
                        break
                if improved:
                    break
finally:
    put(best)
    score()
print(sym, b0, '->', bs)
