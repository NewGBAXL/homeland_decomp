#!/usr/bin/env python3
"""census.py [--min P] [--max P] [--json out.json] [--top N]

Classifies every non-exact function in build/GHEE91/report.json by the kind of miss, so work
can go by cause instead of by score. Needs a built tree (ninja) and build/binutils; no compiles.

A function compiled into several modules from one shared source (src/shared/X.cpp included by
per-module wrappers) is classified once, from its first module, and its bytes count once per
module (what a fix there is worth).

Classes (regdiag.py's, refined):
  reg-gpr / reg-fpr / reg-both   same instructions, a consistent register permutation
  mixed                          same opcodes, registers differ but not as one permutation
  slot                           only stack offsets differ
  sched                          same instructions, another order
  struct-eq                      same length, different opcodes
  struct-len                     different length

Tags (any class): const-pool (the original reads several float constants off one base
register: a pooled rodata object), frame (prologue/epilogue differs), and one tag per small
opcode hunk, e.g. 'orig+extsh' (only the original has it) or 'ours+mr'.
"""
import json, os, re, sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import regdiag

ROOT = regdiag.ROOT


def real_source(path):
    """A per-module wrapper (#include "shared/X.cpp") -> src/shared/X.cpp."""
    p = os.path.join(ROOT, path)
    try:
        t = open(p, errors='replace').read()
    except OSError:
        return path
    m = re.search(r'^#include\s+"(shared/[^"]+\.(?:cpp|c))"', t, re.M)
    if m and len(t) < 2000:
        return 'src/' + m.group(1)
    return path


def const_pool(ins):
    # `addi rN,rN,0` (the @l half of a lis/addi pair) then a float load at a nonzero offset off rN
    bases = set()
    hits = 0
    for _, op, args in ins:
        m = re.match(r'(r\d+),(r\d+),0$', args)
        if op == 'addi' and m and m.group(1) == m.group(2):
            bases.add(m.group(1))
            continue
        m = re.match(r'f\d+,(-?\d+|0x[0-9a-f]+)\((r\d+)\)$', args)
        if op in ('lfs', 'lfd') and m and m.group(2) in bases and int(m.group(1), 0) != 0:
            hits += 1
    return hits >= 1


def frame_ops(ins):
    keep = ('stwu', 'stmw', 'lmw', 'mflr', 'mtlr', 'stfd', 'psq_st', 'psq_l', 'lfd')
    head = [(op, a) for _, op, a in ins[:24] if op in keep or 'savegpr' in a or 'savefpr' in a]
    tail = [(op, a) for _, op, a in ins[-24:] if op in keep or 'restgpr' in a or 'restfpr' in a]
    return head, tail


def analyse(mod, unit, fn):
    tobj, oobj, _ = regdiag.unit_paths(mod, unit)
    if not tobj or not os.path.exists(tobj) or not os.path.exists(oobj):
        return None
    tgt, our = regdiag.disasm(tobj, fn), regdiag.disasm(oobj, fn)
    if not tgt or not our:
        return None
    cls, diffs = regdiag.classify(tgt, our)
    tags = []
    if cls in ('reg', 'slot'):
        g = regdiag.reg_map(tgt, our, 'r')
        f = regdiag.reg_map(tgt, our, 'f')
        if cls == 'reg':
            consistent = True
            for kind, pairs in (('r', g), ('f', f)):
                want = {}
                for (a, b), n in pairs.most_common():
                    want.setdefault(a, b)
                if len(set(want.values())) != len(want):
                    consistent = False
            cls = 'mixed' if not consistent else 'reg-' + ('both' if g and f else 'fpr' if f else 'gpr')
    elif cls == 'other':
        cls = 'struct-eq' if len(tgt) == len(our) else 'struct-len'
        for tag, i1, i2, j1, j2 in regdiag.hunks(tgt, our):
            a = [x[1] for x in tgt[i1:i2]]
            b = [x[1] for x in our[j1:j2]]
            if len(a) + len(b) > 4:
                tags.append('big-hunk')
                continue
            if a and not b:
                tags.append('orig+' + ' '.join(a))
            elif b and not a:
                tags.append('ours+' + ' '.join(b))
            else:
                tags.append('%s/%s' % (' '.join(a), ' '.join(b)))
    if const_pool(tgt) and not const_pool(our):
        tags.append('const-pool')
    if frame_ops(tgt) != frame_ops(our):
        tags.append('frame')
    return {'cls': cls, 'tags': sorted(set(tags)), 'ntgt': len(tgt), 'nour': len(our), 'ndiff': len(diffs)}


def main():
    argv = sys.argv[1:]
    def opt(name, default):
        if name in argv:
            return argv[argv.index(name) + 1]
        return default
    lo, hi = float(opt('--min', 0)), float(opt('--max', 99.9999))
    top = int(opt('--top', 30))
    out = opt('--json', os.path.join(ROOT, 'build/scratch/census.json'))
    report = json.load(open(os.path.join(ROOT, 'build/GHEE91/report.json')))
    srcs = {u['name']: u.get('metadata', {}).get('source_path') for u in json.load(open(os.path.join(ROOT, 'objdiff.json')))['units']}
    groups = defaultdict(list)  # (real source, fn) -> [(mod, unit, size, pct)]
    for u in report['units']:
        mod, unit = u['name'].split('/')[0], u['name'].split('/')[-1]
        src = real_source(srcs.get(u['name']) or u['name'])
        for f in u.get('functions', []):
            p = f.get('fuzzy_match_percent', 0)
            if p >= 100 or not (lo <= p <= hi):
                continue
            groups[(src, f['name'])].append((mod, unit, int(f.get('size', 0)), p))
    rows = []
    for i, ((src, fn), copies) in enumerate(sorted(groups.items())):
        mod, unit, size, pct = copies[0]
        a = analyse(mod, unit, fn)
        if a is None:
            a = {'cls': 'unknown', 'tags': [], 'ntgt': 0, 'nour': 0, 'ndiff': 0}
        a.update(src=src, fn=fn, pct=pct, size=size, mods=[c[0] for c in copies],
                 bytes=sum(c[2] for c in copies), unmatched=sum(c[2] * (100 - c[3]) / 100 for c in copies))
        rows.append(a)
        if i % 200 == 0:
            print('.. %d/%d' % (i, len(groups)), file=sys.stderr)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    json.dump(rows, open(out, 'w'), indent=0)

    total = sum(r['bytes'] for r in rows)
    print('%d functions (%d with copies), %d bytes not exact\n' % (len(rows), sum(len(r['mods']) for r in rows), total))
    print('By class:')
    by = defaultdict(lambda: [0, 0, 0])
    for r in rows:
        b = by[r['cls']]
        b[0] += 1; b[1] += r['bytes']; b[2] += (r['pct'] >= 99)
    for k, (n, b, n99) in sorted(by.items(), key=lambda kv: -kv[1][1]):
        print('  %-11s %5d fns %8d B  %5.1f%%   (%d at 99%%+)' % (k, n, b, 100.0 * b / total, n99))
    print('\nBy tag (bytes of the functions carrying it; a function can carry several):')
    tb = defaultdict(lambda: [0, 0])
    for r in rows:
        for t in r['tags']:
            tb[t][0] += 1; tb[t][1] += r['bytes']
    for k, (n, b) in sorted(tb.items(), key=lambda kv: -kv[1][1])[:top]:
        print('  %-28s %5d fns %8d B' % (k, n, b))
    print('\nSingle-cause structural misses (one small hunk), by hunk:')
    one = defaultdict(lambda: [0, 0])
    for r in rows:
        hs = [t for t in r['tags'] if t not in ('frame', 'const-pool')]
        if r['cls'].startswith('struct') and len(hs) == 1 and hs[0] != 'big-hunk':
            one[hs[0]][0] += 1; one[hs[0]][1] += r['bytes']
    for k, (n, b) in sorted(one.items(), key=lambda kv: -kv[1][1])[:top]:
        print('  %-28s %5d fns %8d B' % (k, n, b))
    print('\nwrote', os.path.relpath(out, ROOT))


if __name__ == '__main__':
    main()
