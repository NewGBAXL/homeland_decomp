#!/usr/bin/env python3
"""regdiag.py <module> <Unit> <mangled-function> [--fpr] [--no-debug]

(module: main, start, alone, client, server; Unit as in report.json, e.g. main MenuRingYesNo)

Diagnoses a near-miss: what kind of difference it is, and for register misses, which of
MWCC's virtual registers got the wrong physical register and why.

  1. Diffs the original and our object instruction by instruction (branch targets made
     function-relative) and classifies the miss:
       reg       same instructions, only register operands differ
       slot      only r1 (stack) offsets differ
       sched     the same instructions in another order (scheduling, not allocation)
       other     anything else (different instructions or count): look at fs.py
  2. For reg misses, derives the register permutation (ours -> original).
  3. Runs tools/mwcc_debug.sh on the unit as it is in the tree, and maps each wrong register
     back to its virtual register(s): variable name, defining source line and PCode, the
     colouring pass and position, and the neighbour count. Then prints hints from the
     allocation rules in docs/permuter.md.

Needs the mwcc-debugger setup (see tools/mwcc_debug.sh); --no-debug skips step 3.
"""
import os, re, subprocess, sys
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OBJDUMP = os.path.join(ROOT, 'build/binutils/powerpc-eabi-objdump')
VERSION = 'GHEE91'
REG = re.compile(r'\b([rf])(\d{1,2})\b')


def unit_paths(mod, unit):
    """(target .o, our .o, mwcc_debug unit) for a module ('main' for main.dol) and unit name."""
    import json
    for u in json.load(open(os.path.join(ROOT, 'objdiff.json')))['units']:
        n = u['name']
        if n.split('/')[0] == mod and n.endswith('/' + unit) and u.get('base_path'):
            base = u['base_path']
            dbg = base[len('build/%s/src/' % VERSION):-2]
            return os.path.join(ROOT, u['target_path']), os.path.join(ROOT, base), dbg
    return None, None, None


def disasm(obj, sym):
    r = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', '-M', 'broadway', '--disassemble=' + sym, obj],
                       capture_output=True, text=True)
    out, start = [], None
    for l in r.stdout.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+(\S+)\s*(.*)$', l)
        if not m:
            continue
        addr = int(m.group(1), 16)
        if start is None:
            start = addr
        op, args = m.group(2), m.group(3)
        args = re.sub(r'<[^>]*>', '', args).strip()
        if op.startswith('b') and re.fullmatch(r'(?:cr\d,)?[0-9a-f]+', args.split(',')[-1] if args else ''):
            parts = args.split(',')
            try:
                parts[-1] = '.%+d' % (int(parts[-1], 16) - addr)
            except ValueError:
                pass
            args = ','.join(parts)
        out.append((addr - start, op, args))
    return out


def classify(tgt, our):
    if len(tgt) != len(our):
        return 'other', []
    diffs = [(i, t, o) for i, (t, o) in enumerate(zip(tgt, our)) if (t[1], t[2]) != (o[1], o[2])]
    if not diffs:
        return 'match', []
    if all(t[1] == o[1] for _, t, o in diffs):
        def norm_regs(s):
            return REG.sub('R', s)
        def norm_slot(s):
            return re.sub(r'-?(?:0x)?[0-9a-f]+\(r1\)', 'S(r1)', s)
        if all(norm_slot(t[2]) == norm_slot(o[2]) for _, t, o in diffs):
            return 'slot', diffs
        if all(norm_regs(t[2]) == norm_regs(o[2]) for _, t, o in diffs):
            return 'reg', diffs
    if Counter((t[1], t[2]) for t in tgt) == Counter((o[1], o[2]) for o in our):
        return 'sched', diffs
    return 'other', diffs


def reg_map(tgt, our, kind):
    """Counter of (ours, original) register pairs over all instructions (same opcode)."""
    pairs = Counter()
    for t, o in zip(tgt, our):
        if t[1] != o[1]:
            continue
        rt = [a + b for a, b in REG.findall(t[2]) if a == kind]
        ro = [a + b for a, b in REG.findall(o[2]) if a == kind]
        if len(rt) == len(ro):
            for a, b in zip(ro, rt):
                if a != b:
                    pairs[(a, b)] += 1
    return pairs


# (target opcodes, our opcodes) of a small hunk -> what it usually means (codegen tells
# collected in docs/permuter.md and the session notes). '' = nothing on that side.
TELLS = [
    (('mr',), (), 'the original copies a value ours uses in place: a named local for a call result that is\n'
                  '      passed on, a hidden extra argument (mr before a call), or a value kept across a call'),
    ((), ('mr',), 'ours copies a value the original uses in place: drop a named local (or name the inline\n'
                  '      result), or pass the value straight through'),
    (('addi',), (), 'the original keeps an address in a register (&obj->member through an inline accessor,\n'
                    '      or a global passed by const reference)'),
    ((), ('addi',), 'ours keeps an address the original re-adds: read the member directly, not via a pointer local'),
    (('extsb',), None, 'the original sign-extends a byte: the value is s8 (field, param or an int-returning accessor)'),
    (None, ('extsb',), 'ours sign-extends a byte the original does not: the value or field is u8/int there'),
    (('extsh',), None, 'the original sign-extends a halfword: an s16 local/param, or an int accessor narrowed to s16'),
    (None, ('extsh',), 'ours sign-extends a halfword: widen the local to int or read it as u16'),
    (('clrlwi',), None, 'the original narrows to u8/u16: a u8 return or param, or an explicit (u16) cast at the load'),
    (None, ('clrlwi',), 'ours narrows: make the return/param int or bool, or write `x ? 1 : 0`'),
    (('b',), (), 'an extra branch in the original: a `case N: break;`, a do-while retry loop, or if/else shape'),
    ((), ('b',), 'ours has an extra branch: loop or switch shape differs (for vs while, case order)'),
    (('beq',), ('bne',), 'branch sense inverted: swap the if/else bodies or invert the condition'),
    (('bne',), ('beq',), 'branch sense inverted: swap the if/else bodies or invert the condition'),
    (('li',), (), 'the original materialises a constant ours reuses: a separate literal, or a bool from a helper'),
    ((), ('li',), 'ours materialises a constant the original reuses from a register'),
    (('mr',), ('li',), 'the original copies a register where ours loads a constant: a variable reused for the value'),
    (('li',), ('mr',), 'ours copies where the original loads a constant: use the literal'),
    (('lwz',), (), 'the original reloads a value (a member read twice, or through a pointer that may alias)'),
    ((), ('lwz',), 'ours reloads a value the original keeps: read it once into a local, or mark the pointer const'),
    (('lhz',), (), 'the original reloads a halfword: read the member again instead of reusing a local'),
    ((), ('lhz',), 'ours reloads a halfword the original keeps in a register'),
    (('stw',), (), 'the original stores something ours does not (a spill, a field write, or a struct copy)'),
    ((), ('stw',), 'ours stores something the original does not (a temp spilled, a by-value copy)'),
    (('fmr',), (), 'the original copies a float: an f32 temp or an f32 inline'),
    ((), ('fmr',), 'ours copies a float the original uses in place'),
]


def tell(a, b):
    for ta, tb, msg in TELLS:
        if (ta is None or tuple(a) == ta) and (tb is None or tuple(b) == tb):
            return msg
        if ta is None and tb and tb[0] in b and not a:
            return msg
        if tb is None and ta and ta[0] in a and not b:
            return msg
    for ta, tb, msg in TELLS:  # looser: any one-opcode hint present on its side
        if ta and len(ta) == 1 and ta[0] in a and (tb is None or not tb):
            return msg
        if tb and len(tb) == 1 and tb[0] in b and (ta is None or not ta):
            return msg
    return ''


def hunks(tgt, our):
    import difflib
    A = [x[1] for x in tgt]
    B = [x[1] for x in our]
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    return [(tag, i1, i2, j1, j2) for tag, i1, i2, j1, j2 in sm.get_opcodes() if tag != 'equal']


def parse_assigned(path, pre):
    """[(vreg, phys, name, neighbour count, flags, neighbour set)] in colouring order."""
    txt = open(path).read()
    out = []
    for m in re.finditer(r'^(%s\d+) -> (\S+)([^\n]*)\n((?:[ \t].*\n?)*)' % pre, txt, re.M):
        vr, phys, name, body = m.groups()
        nb = re.search(r'^\s+neighbors: (\d+)(?: \(([^)]*)\))?', body, re.M)
        fl = re.search(r'^\s+flags:(.*)$', body, re.M)
        nbs = set(nb.group(2).split()) if nb and nb.group(2) else set()
        out.append((vr, phys, name.strip(), int(nb.group(1)) if nb else -1, fl.group(1).strip() if fl else '', nbs))
    return out


def deflines(pcode_path, pre):
    """vreg -> (source line, first PCode defining it)."""
    d = {}
    for l in open(pcode_path).read().splitlines():
        m = re.match(r'\s*(\d*)\s+(\S+)\s+(\S+?)(?:,|\s|$)', l)
        if m and re.fullmatch(r'%s\d+' % pre, m.group(3)) and m.group(3) not in d:
            d[m.group(3)] = (m.group(1), l.strip())
    return d


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if len(args) != 3:
        sys.exit(__doc__)
    mod, unit, fn = args
    kind = 'f' if '--fpr' in sys.argv else 'r'
    tobj, oobj, dbgunit = unit_paths(mod, unit)
    if not tobj:
        sys.exit('no objdiff unit %s/.../%s' % (mod, unit))
    for p in (tobj, oobj):
        if not os.path.exists(p):
            sys.exit('missing %s (run ninja)' % p)
    tgt, our = disasm(tobj, fn), disasm(oobj, fn)
    if not tgt or not our:
        sys.exit('function %s not found in both objects' % fn)
    cls, diffs = classify(tgt, our)
    print('%s: %d vs %d instructions, %d differ: %s' % (fn, len(tgt), len(our), len(diffs), cls))
    for i, t, o in diffs[:12]:
        print('  %4x  %-8s %-24s | %-8s %s' % (t[0], t[1], t[2], o[1], o[2]))
    if cls == 'sched':
        print('\nScheduling only: allocation is right, the order differs. Try statement order, a named\n'
              'local for a value used later, const locals/params, or reading a value through an inline.')
    elif cls == 'slot':
        print('\nStack slots only: see "Stack slots" in docs/permuter.md (declaration order, inline\n'
              'locals and by-value argument copies go below function-scope locals).')
    elif cls == 'other':
        hs = hunks(tgt, our)
        print('\nStructural difference, %d opcode hunk(s) (original | ours):' % len(hs))
        for tag, i1, i2, j1, j2 in hs[:6]:
            a = [x[1] for x in tgt[i1:i2]]
            b = [x[1] for x in our[j1:j2]]
            ctx = tgt[max(0, i1 - 1):i2 + 1]
            print('  @%x %s: %s | %s' % (tgt[min(i1, len(tgt) - 1)][0], tag, ' '.join('%s %s' % (x[1], x[2]) for x in tgt[i1:i2]) or '-',
                                         ' '.join('%s %s' % (x[1], x[2]) for x in our[j1:j2]) or '-'))
            h = tell(a, b)
            if h:
                print('      hint: ' + h)
        if len(hs) > 6:
            print('  ... and %d more; see fs.py' % (len(hs) - 6))
    if cls not in ('reg', 'sched') and kind == 'r' and cls != 'match':
        if cls == 'other':
            return
    pairs = reg_map(tgt, our, kind) if cls in ('reg', 'slot') else {}
    if pairs:
        want = {}
        for (a, b), n in pairs.most_common():
            want.setdefault(a, b)
        print('\nRegister permutation (ours -> original): ' + ', '.join('%s->%s' % kv for kv in sorted(want.items(), key=lambda kv: int(kv[0][1:]))))
        def remap(s):
            return REG.sub(lambda m: want.get(m.group(0), m.group(0)) if m.group(1) == kind else m.group(0), s)
        # registers are reused over a function, so only the differing instructions must agree
        bad = [(t_, o) for _, t_, o in diffs if (t_[1], t_[2]) != (o[1], remap(o[2]))]
        if len(set(want.values())) != len(want):
            bad = bad or [(t_, o) for _, t_, o in diffs]
        if bad and cls == 'reg':
            cls = 'mixed'
            print('Not a consistent permutation (%d instructions still differ after remapping), e.g.:' % len(bad))
            for t_, o in bad[:4]:
                print('  %4x  %-8s %-24s | %-8s %s' % (t_[0], t_[1], t_[2], o[1], remap(o[2])))
            print('So it is not (only) allocation: a value is copied, propagated or scheduled differently.\n'
                  'The dump below still shows which variables are involved.')
    if '--no-debug' in sys.argv or not pairs:
        return
    out = os.path.join(ROOT, 'build', 'permuter', 'regdiag_' + fn[:40])
    r = subprocess.run([os.path.join(ROOT, 'tools/mwcc_debug.sh'), dbgunit, fn, out],
                       capture_output=True, text=True, cwd=ROOT)
    kname = 'fpr' if kind == 'f' else 'gpr'
    files = sorted((f for f in os.listdir(out) if re.match(r'regalloc-%s-pass-\d+-assigned\.txt$' % kname, f)),
                   key=lambda f: int(re.search(r'pass-(\d+)', f).group(1))) if os.path.isdir(out) else []
    if not files:
        print('mwcc_debug produced no allocation dump:\n' + (r.stdout + r.stderr)[-1500:])
        return
    pc = [f for f in os.listdir(out) if 'before-regalloc' in f]
    defs = deflines(os.path.join(out, pc[0]), kind) if pc else {}
    print('\nAllocation (debug dump in %s):' % os.path.relpath(out, ROOT))
    holders = defaultdict(list)
    rows = []
    for f in files:
        ps = int(re.search(r'pass-(\d+)', f).group(1))
        for pos, (vr, phys, name, nb, fl, nbs) in enumerate(parse_assigned(os.path.join(out, f), kind)):
            rows.append((ps, pos, vr, phys, name, nb, fl, nbs))
            holders[phys].append((ps, pos, vr, name))
    wrong = [r for r in rows if r[3] in want]
    for ps, pos, vr, phys, name, nb, fl, nbs in wrong[:12]:
        line, code = defs.get(vr, ('', ''))
        print('  pass %d #%-2d %-5s %-12s -> %-4s wants %-4s  n=%-3d line %-5s %s' % (
            ps, pos, vr, name[:12], phys, want[phys], nb, line, code[:50]))
    if cls == 'mixed':
        return
    print('\nHints:')
    seen = set()
    for ps, pos, vr, phys, name, nb, fl, nbs in wrong[:6]:
        tgt_reg = want[phys]
        # only values live at the same time (neighbours) compete for the register
        rivals = [h for h in holders.get(tgt_reg, []) if h[2] != vr and h[2] in nbs]
        if tgt_reg in nbs:
            print('  %s interferes with the physical %s itself (an argument/return/call clobber): the\n'
                  '    original must have had a different live range here (copy or call order).' % (vr, tgt_reg))
        for rps, rpos, rvr, rname in rivals:
            key = tuple(sorted((vr, rvr)))
            if key in seen:
                continue
            seen.add(key)
            a = '%s%s' % (vr, ' (%s)' % name if name else '')
            b = '%s%s' % (rvr, ' (%s)' % rname if rname else '')
            if rps != ps:
                print('  %s and %s are coloured in different passes (%d vs %d): a value with more than 28\n'
                      '    neighbours moves to a later pass and is coloured earlier. Add or remove neighbours\n'
                      '    (an extra live temp, & 0xFFFF) to move one of them.' % (a, b, ps, rps))
            else:
                first, second = (a, b) if pos < rpos else (b, a)
                print('  %s is coloured before %s (higher vreg numbers go first in a pass) and takes\n'
                      '    the register the original gives the other. Swap their numbering: params < named\n'
                      '    locals (declaration order) < front-end temps (reverse creation) < back-end temps.\n'
                      '    Try swapping declarations, naming the value (or un-naming it: an inline result\n'
                      '    merges into the temps), or reading one through an inline.' % (first, second))
    if not seen:
        print('  no clear rival: the wanted register is free here; check neighbour counts and the\n'
              '  colouring order above, or the scheduling around the first difference.')


if __name__ == '__main__':
    main()
