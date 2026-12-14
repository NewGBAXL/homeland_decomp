#!/usr/bin/env python3
# globover.py <unit> <base> <var> [--print]: rewrite FIELD(<base>, T *, off)
# accesses in src/avetcp/<unit>.c as <var>.mXX members (named by offset)
# and print the struct fields they need. <base> is the expression as it
# appears (e.g. '&lbl_804A2480' or 'AT_ReasmParam'), <var> the struct
# lvalue to use (e.g. 'lbl_804A2480'). An offset used with two types gets
# the majority type; the other accesses read it through a cast. Only the
# FIELD/FIELD_B forms are touched.
import re, sys
from collections import Counter, defaultdict
unit, base, var = sys.argv[1:4]
p = 'src/avetcp/%s.c' % unit
s = open(p).read()
pat = re.compile(r'FIELD(_B)?\(\s*%s\s*,\s*([^,]+?)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\)' % re.escape(base))
types = defaultdict(Counter)
for m in pat.finditer(s):
    types[int(m.group(3), 0)][m.group(2).strip()] += 1
pick = {o: c.most_common(1)[0][0] for o, c in types.items()}
def elem(tp):  # 's32 *' -> 's32', 'u8 **' -> 'u8 *'
    return tp[:tp.rindex('*')].strip()
def rep(m):
    o = int(m.group(3), 0); tp = m.group(2).strip(); f = '%s.m%X' % (var, o)
    return f if tp == pick[o] else '(*(%s)&%s)' % (tp, f)
if '--print' not in sys.argv:
    s2, n = pat.subn(rep, s)
    open(p, 'w').write(s2)
    print('// %d accesses rewritten' % n)
for o in sorted(pick):
    print('    /* 0x%02X */ %s m%X;' % (o, elem(pick[o]), o))
