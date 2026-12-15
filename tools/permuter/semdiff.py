#!/usr/bin/env python3
"""Semantic diff of non-exact functions: find likely behaviour bugs, not codegen noise.

For each function under 100% in report.json, both the original and our object are reduced
to a multiset of tokens that carry meaning and survive register allocation and scheduling:

  CALL           a call (bl), counted (save/restore helpers dropped)
  NAME:name      the callee's name: low weight, since a renamed function shows up here too
  K:op:value     a load of a constant from read-only data: its value (so a constant pool laid
                 out differently doesn't count, but a wrong constant does)
  G:LD|ST:op     a load or store of other global data (names and layout may differ)
  LD:op:disp     a load from a non-stack base: the field offset, width and signedness
  ST:op:disp     a store to a non-stack base
  IMM:op:value   an immediate operand (li, lis, addi/addis off a non-stack base, cmpwi,
                 cmplwi, mulli, andi., ori, xori, subfic, srawi)
  CMP:op         a compare kind (signed/unsigned, word/float)
  FOP:op         a float operation (fadds, fmuls, fdivs, ...)
  EXT:op         a width conversion (extsb, extsh, clrlwi n)

Tokens that appear more often on one side are printed. A difference in calls, field
offsets, constants or compare kinds usually means the source does something else (a
wrong field, a missing call, an inverted or signed/unsigned compare), which the match
percentage alone doesn't show. Registers, order, `mr`, branches and stack offsets are
ignored, so a function that differs only in codegen prints nothing.

Usage: semdiff.py [--mod alone] [--src REGEX] [--min P] [--where FUNC] [--kinds CALL,LD,ST,IMM,CMP,FOP,EXT]
                  [--json out.json]
"""
import collections
import json
import os
import re
import struct
import subprocess
import sys

ROOT = subprocess.run(['git', 'rev-parse', '--show-toplevel'], capture_output=True, text=True).stdout.strip()
ROOT = os.environ.get('HOMELAND_ROOT', ROOT)
OBJDUMP = os.path.join(ROOT, 'build/binutils/powerpc-eabi-objdump')

LOADS = {'lbz', 'lbzu', 'lbzx', 'lha', 'lhau', 'lhz', 'lhzu', 'lwz', 'lwzu', 'lfs', 'lfsu', 'lfd', 'lfdu',
         'psq_l', 'lmw'}
STORES = {'stb', 'stbu', 'sth', 'sthu', 'stw', 'stwu', 'stfs', 'stfsu', 'stfd', 'stfdu', 'psq_st', 'stmw'}
IMMS = {'li', 'lis', 'addi', 'addis', 'cmpwi', 'cmplwi', 'mulli', 'andi.', 'andis.', 'ori', 'oris', 'xori',
        'subfic', 'srawi', 'addic', 'addic.'}
CMPS = {'cmpw', 'cmplw', 'cmpwi', 'cmplwi', 'fcmpo', 'fcmpu'}
FOPS = {'fadds', 'fsubs', 'fmuls', 'fdivs', 'fadd', 'fsub', 'fmul', 'fdiv', 'fmadds', 'fmsubs', 'fnmsubs',
        'fnmadds', 'fneg', 'fabs', 'frsp', 'fctiwz', 'fres', 'frsqrte', 'fsel'}
HELPERS = re.compile(r'^_(save|rest)(gpr|fpr)_\d+$|^__(save|restore)_(gpr|fpr)')


class Obj:
    """An object's functions (with relocations), symbols and data bytes."""

    def __init__(self, path):
        self.funcs = {}
        self.syms = {}   # name -> (section, value)
        self.data = {}   # section -> bytes
        r = subprocess.run([OBJDUMP, '-t', path], capture_output=True, text=True)
        for l in r.stdout.splitlines():
            m = re.match(r'^([0-9a-f]{8})\s.{7}\s(\S+)\s+[0-9a-f]+\s+(\S+)$', l)
            if m:
                self.syms[m.group(3)] = (m.group(2), int(m.group(1), 16))
        r = subprocess.run([OBJDUMP, '-s', path], capture_output=True, text=True)
        sec = None
        for l in r.stdout.splitlines():
            m = re.match(r'^Contents of section (\S+):', l)
            if m:
                sec = m.group(1)
                self.data[sec] = bytearray()
                continue
            m = re.match(r'^ ([0-9a-f]+) ((?:[0-9a-f]{2,8} ?){1,4})', l)
            if m and sec:
                base = int(m.group(1), 16)
                raw = bytes.fromhex(m.group(2).replace(' ', ''))
                buf = self.data[sec]
                if len(buf) < base:
                    buf.extend(b'\0' * (base - len(buf)))
                buf[base:base + len(raw)] = raw
        r = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn', '-M', 'broadway', path],
                           capture_output=True, text=True)
        cur, last = None, None
        for l in r.stdout.splitlines():
            m = re.match(r'^[0-9a-f]+ <(.+)>:$', l)
            if m:
                cur = self.funcs.setdefault(m.group(1), [])
                last = None
                continue
            if cur is None:
                continue
            m = re.match(r'^\s+[0-9a-f]+:\s+(R_PPC_\w+)\s+(\S+)', l)
            if m and last is not None:
                op, args, _ = cur[last]
                sm = re.match(r'^(.*?)(?:\+(0x[0-9a-f]+))?$', m.group(2))
                cur[last] = (op, args, (m.group(1), sm.group(1), int(sm.group(2) or '0', 16)))
                continue
            m = re.match(r'^\s+[0-9a-f]+:\s+(\S+)\s*(.*)$', l)
            if m:
                args = re.sub(r'\s*<[^>]*>', '', m.group(2)).strip()
                cur.append((m.group(1), args, None))
                last = len(cur) - 1

    def where(self, rel):
        """(section, offset) a relocation points at, or None."""
        s = self.syms.get(rel[1])
        if not s:
            return (rel[1], rel[2]) if rel[1].startswith('.') else None
        return (s[0], s[1] + rel[2])

    def value(self, op, loc):
        """The constant a load of op reads at loc, if loc is in read-only data we hold."""
        sec, off = loc
        if not any(sec.startswith(p) for p in ('.rodata', '.sdata2', '.sbss2')):
            return None
        buf = self.data.get(sec)
        fmt = {'lfs': '>f', 'lfd': '>d', 'lwz': '>I', 'lhz': '>H', 'lha': '>h', 'lbz': '>B',
               'psq_l': '>f'}.get(op)
        if buf is None or fmt is None:
            return None
        n = struct.calcsize(fmt)
        if off < 0 or off + n > len(buf):
            return None
        v = struct.unpack(fmt, bytes(buf[off:off + n]))[0]
        return ('%.7g' % v) if fmt in ('>f', '>d') else str(v)


DEST_OPS_SKIP = STORES | CMPS | {'b', 'bl', 'blr', 'bctr', 'bctrl', 'mtctr', 'mtlr', 'mtspr'}
VOLATILE = ['r0'] + ['r%d' % i for i in range(3, 13)]


class Tally(collections.Counter):
    """A Counter that remembers which instruction raised each token (for --where)."""

    def __init__(self):
        super().__init__()
        self.cur = 0
        self.where = collections.defaultdict(list)

    def __setitem__(self, k, v):
        if v > self.get(k, 0):
            self.where[k].append(self.cur)
        super().__setitem__(k, v)


def tokens(insns, obj, tally=None):
    out = tally if tally is not None else collections.Counter()
    known = {}  # register -> (section, offset): an address into the object's data
    alias = {}  # register -> (offset, token index): base + offset from a struct pointer's addi
    pending = {}  # addi number -> its IMM token, dropped if its result is used as a base
    nadd = 0
    for n, (op, args, rel) in enumerate(insns):
        if tally is not None:
            tally.cur = n
        a = [x.strip() for x in args.split(',')] if args else []
        base_op = op.rstrip('u') if op not in ('bdnzu',) else op
        if op == 'bl':
            name = rel[1] if rel else '?'
            if not HELPERS.search(name):
                out['CALL'] += 1  # names differ between the original and ours (renames), so count
                out['NAME:' + name] += 1
            for r in VOLATILE:
                known.pop(r, None)
                alias.pop(r, None)
            continue
        dest = a[0] if a and op not in DEST_OPS_SKIP and not op.startswith('b') else None
        if op in LOADS or op in STORES:
            m = re.search(r'(-?\d+)\((r\d+)\)', args)
            kind = 'LD' if op in LOADS else 'ST'
            loc = None
            if rel and rel[0].endswith('_LO'):
                loc = obj.where(rel)
            elif m and m.group(2) in known:
                s, o = known[m.group(2)]
                loc = (s, o + int(m.group(1)))
            if loc is not None:
                v = obj.value(base_op, loc) if kind == 'LD' else None
                out['K:%s:%s' % (base_op, v) if v is not None else 'G:%s:%s' % (kind, base_op)] += 1
            elif m and m.group(2) != 'r1' and not rel:
                disp = int(m.group(1))
                if m.group(2) in alias:
                    off, idx = alias[m.group(2)]
                    disp += off
                    tok = pending.pop(idx, None)
                    if tok:
                        out[tok] -= 1
                out['%s:%s:%s' % (kind, base_op, disp)] += 1
            if dest and kind == 'LD':
                known.pop(dest, None)
                alias.pop(dest, None)
            continue
        if rel and op in ('addi', 'lis', 'addis', 'ori') and dest:
            loc = obj.where(rel)
            if loc is not None and rel[0].endswith('_LO'):
                known[dest] = loc
            else:
                known.pop(dest, None)
            continue
        if op == 'addi' and len(a) == 3 and a[1] in known and re.fullmatch(r'-?\d+', a[2]):
            s, o = known[a[1]]
            known[dest] = (s, o + int(a[2]))
            continue
        if op == 'mr' and len(a) == 2 and a[1] in known:
            known[dest] = known[a[1]]
            continue
        if dest:
            known.pop(dest, None)
            alias.pop(dest, None)
        if op == 'addi' and len(a) == 3 and a[1] not in ('r1', 'r0') and re.fullmatch(r'-?\d+', a[2]):
            # maybe &p->member: if the result is used as a base, its offset joins the access
            tok = 'IMM:addi:%d' % int(a[2])
            out[tok] += 1
            nadd += 1
            idx = nadd
            pending[idx] = tok
            prev = alias.get(a[1])
            alias[dest] = ((prev[0] if prev else 0) + int(a[2]), idx)
            continue
        if op == 'mr' and len(a) == 2 and a[1] in alias:
            alias[dest] = alias[a[1]]
            continue
        if op in CMPS:
            out['CMP:' + op] += 1
        if op in IMMS and a and not rel:
            if op in ('addi', 'addis', 'addic', 'addic.') and len(a) > 1 and a[1] == 'r1':
                continue
            v = a[-1]
            if re.fullmatch(r'-?(0x)?[0-9a-f]+', v):
                out['IMM:%s:%s' % (op, int(v, 0))] += 1
            continue
        if op in FOPS:
            out['FOP:' + op] += 1
            continue
        if op in ('extsb', 'extsh', 'extsb.', 'extsh.'):
            out['EXT:' + op.rstrip('.')] += 1
        elif op in ('clrlwi', 'clrlwi.') and a:
            out['EXT:clrlwi:' + a[-1]] += 1
    return +out


def main():
    argv = sys.argv[1:]

    def opt(name, default=None):
        return argv[argv.index(name) + 1] if name in argv else default

    mod = opt('--mod', 'alone')
    srcre = re.compile(opt('--src', '.'))
    lo = float(opt('--min', 0))
    kinds = set(opt('--kinds', 'CALL,NAME,K,G,LD,ST,IMM,CMP,FOP,EXT').split(','))
    jout = opt('--json')
    calib = '--calibrate' in argv
    where = opt('--where')  # a function name: show the instructions behind its differing tokens  # run over exact functions too, to see the tool's own noise

    rep = json.load(open(os.path.join(ROOT, 'build/GHEE91/report.json')))
    units = {u['name']: u for u in json.load(open(os.path.join(ROOT, 'objdiff.json')))['units']}
    rows, noise, checked = [], 0, 0
    for u in rep['units']:
        name = u['name']
        if name.split('/')[0] != mod or not srcre.search(name):
            continue
        meta = units.get(name)
        if not meta or not meta.get('base_path') or not meta.get('target_path'):
            continue
        fns = [f for f in u.get('functions', []) if (f.get('fuzzy_match_percent') or 0) >= lo and
               ((f.get('fuzzy_match_percent') or 0) < 100 or calib)]
        if not fns:
            continue
        tobj, oobj = os.path.join(ROOT, meta['target_path']), os.path.join(ROOT, meta['base_path'])
        if not (os.path.exists(tobj) and os.path.exists(oobj)):
            continue
        TO, OO = Obj(tobj), Obj(oobj)
        T, O = TO.funcs, OO.funcs
        for f in fns:
            fn = f['name']
            if fn not in T or fn not in O:
                continue
            a, b = tokens(T[fn], TO), tokens(O[fn], OO)
            da, db = a - b, b - a
            # a constant read from data one side holds, the other reads from data it can't see
            for x, y in ((da, db), (db, da)):
                for k in list(x):
                    if k.startswith('G:LD:'):
                        op = k.split(':')[2]
                        for k2 in [k2 for k2 in y if k2.startswith('K:%s:' % op)]:
                            n = min(x[k], y[k2])
                            x[k] -= n
                            y[k2] -= n
                x += collections.Counter()
                y += collections.Counter()
            da += collections.Counter()
            db += collections.Counter()
            only_t = {k: v for k, v in da.items() if k.split(':')[0] in kinds}
            only_o = {k: v for k, v in db.items() if k.split(':')[0] in kinds}
            pct = f.get('fuzzy_match_percent') or 0
            real = [k for k in list(only_t) + list(only_o) if not k.startswith('NAME:')]
            if pct >= 100:
                checked += 1
                noise += bool(real)
                continue
            if where and fn == where:
                for side, insns, obj, only in (('orig', T[fn], TO, only_t), ('ours', O[fn], OO, only_o)):
                    tl = Tally()
                    tokens(insns, obj, tl)
                    for k in sorted(only):
                        for i in tl.where.get(k, []):
                            lo_, hi_ = max(0, i - 3), min(len(insns), i + 2)
                            ctx = ' ; '.join('%s %s' % (x[0], x[1]) for x in insns[lo_:hi_])
                            print('%s %-16s @%x: %s' % (side, k, i * 4, ctx))
            if real:
                rows.append({'unit': name, 'fn': fn, 'pct': pct, 'orig': only_t, 'ours': only_o})
    rank = {'NAME': 0, 'K': 4, 'G': 1, 'CALL': 5, 'LD': 4, 'ST': 4, 'CMP': 3, 'IMM': 2, 'FOP': 2, 'EXT': 1}
    for r in rows:
        r['score'] = sum(rank[k.split(':')[0]] * v for k, v in list(r['orig'].items()) + list(r['ours'].items()))
    rows.sort(key=lambda r: -r['score'])
    for r in rows:
        fmt = lambda d: ' '.join('%s%s' % (k, '' if v == 1 else 'x%d' % v) for k, v in sorted(d.items()))
        print('%4d %6.2f %s %s' % (r['score'], r['pct'], r['unit'].split('/')[-1], r['fn']))
        if r['orig']:
            print('        orig only: ' + fmt(r['orig']))
        if r['ours']:
            print('        ours only: ' + fmt(r['ours']))
    if calib:
        print('calibration: %d of %d exact functions show a token difference' % (noise, checked))
    print('%d functions with semantic differences' % len(rows))
    if jout:
        json.dump(rows, open(jout, 'w'), indent=1)


if __name__ == '__main__':
    main()
