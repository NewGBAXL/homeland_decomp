#!/usr/bin/env python3
"""argscan.py [--selftest] [--min P] [-j N] [unit-regex]
argscan.py --callee NAME...

Looks for two kinds of behaviour bug that a high score hides, in every non-exact function at
P% or more (default 60). Needs a built tree; nothing is compiled except by --selftest.

  args   a call where the original loads an argument register that ours doesn't: our call drops
         an argument (AT_IP6_RouteIer never passed the user's event hook)
  stack  as many stack addresses taken as in the original, but a different number of distinct
         ones, or two that the original has within 4 bytes (a pointer into one object) and we have
         12 or more apart (two objects): we may pass the wrong buffer (tcp_connect passed an array
         it never set, where the original points 4 bytes into the one it has just cleared)

A hit is a lead, not a bug: most 'args' hits are scratch registers, and most
'stack' hits are locals laid out in another order. Read both sides with
od.py or regdiag.py, and use --callee to see which argument registers the callee really reads
before its first call (from the original's objects).

--selftest rebuilds the versions from before three such fixes and fails unless it flags them.
"""
import argparse, glob, os, re, shlex, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore

ROOT = pscore.ROOT
OBJDUMP = (glob.glob(os.path.join(ROOT, 'build/binutils/*objdump*')) or ['powerpc-eabi-objdump'])[0]
# instructions whose first operand is not a general register they write
NO_WRITE = re.compile(r'^(st|cmp|b|mt|cr|sync|isync|dcb|icb|nop|tw|f|psq|lf)')
# (commit of the fix, unit, function, check): the parent commit has the bug
KNOWN = [('84edf9e0', 'main/avetcp/dix_2', 'AT_DIX_Open', 'args'),
         ('023f1be1', 'main/avetcp/ip6route', 'AT_IP6_RouteIer', 'args'),
         ('ddc86295', 'main/avetcp/api_2', 'tcp_connect', 'stack')]


def functions(obj):
    """{symbol: [(op, operands) or ('RELOC', type, symbol)]}"""
    out = subprocess.run([OBJDUMP, '-dr', obj], capture_output=True, text=True).stdout
    res, cur = {}, None
    for l in out.split('\n'):
        m = re.match(r'^[0-9a-f]+ <(.+)>:$', l)
        if m:
            cur = res.setdefault(m[1], [])
            continue
        if cur is None:
            continue
        m = re.search(r'(R_PPC_\w+)\s+(\S+)', l)
        if m:
            cur.append(('RELOC', m[1], m[2].split('+')[0]))
            continue
        q = l.split('\t')
        if len(q) >= 3 and q[2].strip():
            t = q[2].split(None, 1)
            cur.append((t[0], t[1] if len(t) > 1 else ''))
    return res


def reads_writes(op, a):
    """(general registers read, general register written or None)"""
    regs = [int(x) for x in re.findall(r'\br(\d+)\b', a)]
    if regs and a.startswith('r') and not NO_WRITE.match(op):
        return regs[1:], regs[0]
    return regs, None


def calls(code):
    """[(callee, argument registers set for it)]: written since the last call and not read again.
    A register that is only compared still counts as set."""
    res, live, pending = [], set(), False
    for x in code:
        if x[0] == 'RELOC':
            if pending and x[1] == 'R_PPC_REL24':
                if not re.match(r'_(rest|save)[gf]pr_', x[2]):  # register save/restore helpers take no arguments
                    res.append((x[2], frozenset(live)))
                    live = set()
                pending = False
            continue
        op, a = x
        if op == 'blrl':
            res.append(('*', frozenset(live)))
            live = set()
        elif op == 'bl':
            pending = True
        else:
            rd, wr = reads_writes(op, a)
            if not op.startswith('cmp'):
                live -= set(rd)
            if wr is not None and 3 <= wr <= 10:
                live.add(wr)
    return res


def check_args(t, o):
    a, b = calls(t), calls(o)
    if len(a) != len(b):
        return None
    hits = ['%s#%d +%s' % (x[0], i, ','.join('r%d' % r for r in sorted(x[1] - y[1])))
            for i, (x, y) in enumerate(zip(a, b)) if x[1] - y[1]]
    return '; '.join(hits[:4]) or None


def stack_addrs(code):
    res = []
    for x in code:
        m = re.match(r'r(\d+),r1,(\d+)$', x[1]) if x[0] == 'addi' else None
        if m and m[1] not in ('1', '11'):
            res.append(int(m[2]))
    return res


def check_stack(t, o):
    a, b = stack_addrs(t), stack_addrs(o)
    if len(a) != len(b):
        return None
    if len(set(a)) != len(set(b)):
        return 'distinct %d, ours %d: %s | %s' % (len(set(a)), len(set(b)), a, b)
    for i in range(len(a)):
        for j in range(i):
            if 0 < abs(a[i] - a[j]) <= 4 and abs(b[i] - b[j]) >= 12:
                return 'r1+%d and +%d, ours +%d and +%d: %s | %s' % (a[j], a[i], b[j], b[i], a, b)
    return None


CHECKS = {'args': check_args, 'stack': check_stack}


def scan(pattern, low, jobs):
    cfg = {u['name']: u for u in pscore._objdiff_units()}

    def unit(item):
        name, fs = item
        c = cfg.get(name) or {}
        bad = {f: p for f, p in fs.items() if low <= p < 100}
        if not bad or not re.search(pattern, name) or not c.get('target_path') or not c.get('base_path'):
            return []
        t, o = [functions(os.path.join(ROOT, c[k])) for k in ('target_path', 'base_path')]
        src = pscore.real_source((c.get('metadata') or {}).get('source_path') or name)
        return [(k, p, src, f, hit) for f, p in bad.items() if f in t and f in o
                for k, check in CHECKS.items() for hit in [check(t[f], o[f])] if hit]

    with ThreadPoolExecutor(jobs) as ex:
        hits = sorted((h for r in ex.map(unit, pscore.report().items()) for h in r), key=lambda h: (h[0], -h[1]))
    seen = set()
    for k, p, src, f, hit in hits:
        if (k, src, f) not in seen:
            seen.add((k, src, f))
            print('%-5s %.2f %s %s | %s' % (k, p, src, f, hit))
    print(', '.join('%s: %d functions' % (k, sum(s[0] == k for s in seen)) for k in CHECKS))


def selftest():
    cfg = {u['name']: u for u in pscore._objdiff_units()}
    ok = True
    for rev, unit, fn, kind in KNOWN:
        c = cfg[unit]
        path = c['metadata']['source_path']
        src = pscore.Source(path, units=[c])
        d = tempfile.mkdtemp(prefix='as_', dir=os.path.join(ROOT, 'build/scratch'))
        try:
            f = os.path.join(d, os.path.basename(path))
            with open(f, 'wb') as h:
                h.write(subprocess.run(['git', 'show', '%s^:%s' % (rev, path)], capture_output=True, cwd=ROOT, check=True).stdout)
            cmd = [x for x in shlex.split(src.cmds[0]) if x != '-MMD']
            cmd[cmd.index('-c') + 1] = f
            cmd[cmd.index('-o') + 1] = d
            i = cmd.index('-c')
            cmd[i:i] = ['-i', os.path.dirname(path)]
            subprocess.run(cmd, capture_output=True, cwd=ROOT)
            objs = glob.glob(d + '/*.o')
            hit = None
            if objs:
                t, o = functions(os.path.join(ROOT, c['target_path'])), functions(objs[0])
                hit = CHECKS[kind](t[fn], o[fn])
            print('%s %s before %s: %s' % (kind, fn, rev, hit or ('MISSED' if objs else 'DOES NOT COMPILE')))
            ok = ok and bool(hit)
        finally:
            shutil.rmtree(d, ignore_errors=True)
            src.close()
    print('selftest', 'OK' if ok else 'FAILED')
    return 0 if ok else 1


def callee(names):
    rep, found = pscore.report(), set()
    for u in pscore._objdiff_units():
        for n in names:
            if n not in rep.get(u['name'], {}) or not u.get('target_path'):
                continue
            rd, wr, head = set(), set(), []
            for x in functions(os.path.join(ROOT, u['target_path'])).get(n, []):
                if x[0] == 'RELOC':
                    continue
                head.append(('%s %s' % x).split(' <')[0])
                r, w = reads_writes(*x)
                rd |= {y for y in r if 3 <= y <= 10 and y not in wr}
                if w is not None:
                    wr.add(w)
                if x[0] in ('bl', 'blrl', 'bctrl'):
                    break
            found.add(n)
            print('%s [%s] reads before its first call: %s' % (n, u['name'], ' '.join('r%d' % y for y in sorted(rd)) or 'none'))
            print('    ' + ' ; '.join(head[:14]))
    for n in names:
        if n not in found:
            print('%s: not found in report.json' % n)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?', default='', help='regex matched against unit names (default all)')
    ap.add_argument('--min', type=float, default=60.0)
    ap.add_argument('-j', type=int, default=4)
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--callee', nargs='+', metavar='NAME')
    a = ap.parse_args()
    if a.selftest:
        sys.exit(selftest())
    if a.callee:
        return callee(a.callee)
    scan(a.unit, a.min, a.j)


if __name__ == '__main__':
    main()
