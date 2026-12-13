#!/usr/bin/env python3
# stackbuf.py <unit>: fix "undefined identifier 'spXX'" errors in
# src/avetcp/<unit>.c (batch 9). m2c names the fields of a stack buffer
# that a call fills (fn(&sp14, 0x14)) as separate spXX but declares only
# the first. This turns the lowest declared spYY below them into a byte
# buffer `u8 spYY[N]` and each spXX into `*(T *)(spYY + off)`; T is the
# type of the FIELD it's assigned to (`FIELD(a, T *, o) = spXX;`), else u8
# at an odd offset and u16 at an even one. `&spYY` becomes `spYY`.
# A declared pointer spYY is left alone: the undeclared spXX becomes its own
# local (batch 11, arp's AT_ARP_AllocPkt(&sp14) outputs).
import re, subprocess, sys
from pathlib import Path

unit = sys.argv[1]
ROOT = Path(__file__).resolve().parent.parent.parent
src = ROOT / 'src/avetcp' / (unit + '.c')
out = subprocess.run(['bash', str(ROOT / 'tools/avetcp/cc.sh'), unit], capture_output=True, text=True, cwd=ROOT).stdout
undef = set(re.findall(r"undefined identifier '(sp[0-9A-F]+)'", out))
L = src.read_text().split('\n')
# function spans
starts = [i for i, l in enumerate(L) if re.match(r'^\S.*\)\s*\{$', l)]
spans = [(s, (starts[k + 1] if k + 1 < len(starts) else len(L))) for k, s in enumerate(starts)]
TYPES = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4}
fixed = 0
for a, b in spans:
    body = '\n'.join(L[a:b])
    used = sorted({u for u in undef if re.search(r'\b%s\b' % u, body)}, key=lambda x: int(x[2:], 16))
    if not used:
        continue
    decl = {}
    orig = {}
    extra = {}
    bases_used = set()
    for i in range(a, b):
        m = re.match(r'^    (?:[\w ]+?\**) ?(sp[0-9A-F]+);$', L[i])
        if m:
            decl[m.group(1)] = i
    used = [u for u in used if u not in decl]
    for u in used:
        off = int(u[2:], 16)
        bases = [d for d in decl if int(d[2:], 16) < off]
        if not bases:
            continue
        base = max(bases, key=lambda d: int(d[2:], 16))
        rel = off - int(base[2:], 16)
        mb = re.match(r'^    ([\w ]+?\**) ?%s;$' % base, L[decl[base]])
        if mb and '*' in mb.group(1):
            # a declared pointer is its own variable (fn(&sp14) fills it):
            # the undeclared one is a separate local, not a field of it
            mt = re.search(r'FIELD\([^;]*?, (\w+) \*, [^;]*?\) = %s;' % u, body)
            t = mt.group(1) if mt and mt.group(1) in TYPES else 'u8 *'
            extra.setdefault(decl[base], []).append('    %s%s%s;' % (t, '' if t.endswith('*') else ' ', u))
            fixed += 1
            continue
        mt = re.search(r'FIELD\([^;]*?, (\w+) \*, [^;]*?\) = %s;' % u, body)
        t = mt.group(1) if mt and mt.group(1) in TYPES else ('u8' if off & 1 else 'u16')
        need = rel + TYPES.get(t, 4)
        di = decl[base]
        m = re.match(r'^    ([\w ]+?\**) ?%s(?:\[(0x[0-9A-F]+)\])?;$' % base, L[di])
        if base not in orig:
            orig[base] = m.group(1).strip() if m else 'u8'
        cur = int(m.group(2), 16) if m and m.group(2) else TYPES.get(orig[base], 4)
        L[di] = '    u8 %s[0x%X];' % (base, max(cur, need, 4))
        for i in range(a, b):
            L[i] = re.sub(r'\b%s\b(?!\[)' % u, '(*(%s *)(%s + 0x%X))' % (t, base, rel), L[i])
        bases_used.add(base)
        fixed += 1
    for di, ls in extra.items():
        L[di] = L[di] + '\n' + '\n'.join(ls)
    # the base: &base is the buffer, a bare base its first field (old type)
    for d in bases_used:
        for i in range(a, b):
            if i == decl[d]:
                continue
            l = re.sub(r'&%s\b' % d, '@@', L[i])
            l = re.sub(r'(?<![\w*(])%s\b(?! \+ 0x)' % d, '(*(%s *)%s)' % (orig[d], d), l)
            L[i] = l.replace('@@', d)
src.write_text('\n'.join(L))
print('%d stack fields fixed' % fixed)
