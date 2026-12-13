#!/usr/bin/env python3
# datasync.py [--write] [--aligned] [--module M] [--unit REGEX] [--sections .bss,.rodata,...]
#
# Brings symbols.txt's data symbols in line with our compiled objects for Matching units.
# objdiff scores a data section as matched only when it is 100%; .bss is paired by symbol name
# and size, and .data/.rodata only compare up to the last named symbol. dtk's guessed blobs
# (one lbl_ over several statics, sizes that include tail padding) therefore score 0 even where
# the build is byte-exact.
#
# For each Matching unit (objdiff.json metadata.complete) and each data section, if our section
# fits the split's range and its bytes equal the target's (zero-filled for .bss), the
# symbols.txt entries in that range are replaced by our object's symbols (name, size, local
# scope; attributes of an old entry at the same address are kept). Skipped when:
#   - an old name that would disappear is referenced from src/ or include/,
#   - one of our global names already exists elsewhere in the module's symbols.txt,
#   - our section is larger than the split range (e.g. weak copies the linker drops).
# --aligned also takes NonMatching units, but only where every existing symbols.txt entry starts
# at one of our symbols and none of ours crosses into the next entry: dtk's boundaries (derived
# from the original's references) all stay; a dtk blob may be split into our statics; and ours
# must cover each entry to within alignment padding (32 bytes, 8 in small-data sections).
# Report-only unless --write. Afterwards: ninja (all targets rebuild), 5 sha1 OK, check report.
import json, os, re, struct, sys, subprocess, collections

ROOT = subprocess.run(['git', 'rev-parse', '--show-toplevel'], capture_output=True, text=True).stdout.strip() or '.'
os.chdir(ROOT)
DATA = ['.data', '.rodata', '.bss', '.sdata', '.sbss', '.sdata2', '.sbss2']
args = sys.argv[1:]
write = '--write' in args
aligned = '--aligned' in args
mod_only = args[args.index('--module') + 1] if '--module' in args else None
unit_re = args[args.index('--unit') + 1] if '--unit' in args else None
secs_only = args[args.index('--sections') + 1].split(',') if '--sections' in args else DATA


def elf(path):
    d = open(path, 'rb').read()
    shoff, = struct.unpack('>I', d[0x20:0x24])
    shentsize, shnum, shstrndx = struct.unpack('>HHH', d[0x2E:0x34])
    sh = []
    for i in range(shnum):
        o = shoff + i * shentsize
        name, typ, flags, addr, off, size, link, info, align, entsize = struct.unpack('>10I', d[o:o + 40])
        sh.append(dict(name=name, type=typ, off=off, size=size, link=link, entsize=entsize))
    strt = sh[shstrndx]
    for s in sh:
        e = d.index(b'\0', strt['off'] + s['name'])
        s['name'] = d[strt['off'] + s['name']:e].decode()
    secs = {}
    for i, s in enumerate(sh):
        if s['name'] in DATA:
            secs[i] = (s['name'], s['size'], b'' if s['type'] == 8 else d[s['off']:s['off'] + s['size']])
    syms = collections.defaultdict(list)
    for s in sh:
        if s['type'] != 2:
            continue
        st = sh[s['link']]
        for k in range(s['size'] // 16):
            o = s['off'] + k * 16
            nm, val, size, info, other, shndx = struct.unpack('>IIIBBH', d[o:o + 16])
            e = d.index(b'\0', st['off'] + nm)
            name = d[st['off'] + nm:e].decode('latin-1')
            if shndx in secs and name and not name.startswith('.') and (info & 0xF) in (0, 1):
                syms[secs[shndx][0]].append((val, size, name, info >> 4))
    out = {}
    for i, (n, size, data) in secs.items():
        out[n] = (size, data, sorted(syms[n]))
    return out


def splits(path):
    res = {}
    cur = None
    for l in open(path):
        m = re.match(r'^(\S.*\.(?:c|cpp|s)):\s*$', l)
        if m:
            cur = m.group(1); res[cur] = {}; continue
        m = re.match(r'^\s+(\.\w+)\s+start:0x([0-9A-Fa-f]+)\s+end:0x([0-9A-Fa-f]+)', l)
        if m and cur:
            res[cur][m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return res


SYM = re.compile(r'^(\S+) = (\.\w+):0x([0-9A-Fa-f]+); // (.*)$')
words = set()
for top in ('src', 'include'):
    for dp, dn, fn in os.walk(top):
        for f in fn:
            if f.endswith(('.c', '.cpp', '.h', '.hpp', '.inc', '.s')):
                words.update(re.findall(r'[A-Za-z_@$][\w@$]*', open(os.path.join(dp, f), encoding='latin-1').read()))

od = json.load(open('objdiff.json'))['units']
bymod = collections.defaultdict(list)
for u in od:
    if not u.get('target_path') or not u.get('base_path'):
        continue
    if not u.get('metadata', {}).get('complete') and not aligned:
        continue
    mod = u['name'].split('/')[0]
    if mod_only and mod != mod_only:
        continue
    if unit_re and not re.search(unit_re, u['name']):
        continue
    bymod[mod].append(u)

tot = collections.Counter()
for mod, units in sorted(bymod.items()):
    cdir = 'config/GHEE91' if mod == 'main' else 'config/GHEE91/' + mod
    sp = splits(cdir + '/splits.txt')
    lines = open(cdir + '/symbols.txt', newline='').read().split('\n')
    parsed = [SYM.match(l.rstrip('\r')) for l in lines]
    globals_ = collections.Counter(m.group(1) for m in parsed if m and 'scope:local' not in m.group(4))
    replace = {}  # (section, start, end) -> new lines
    for u in units:
        key = re.sub(r'^build/GHEE91/(?:\w+/)?obj/', '', u['target_path'])[:-2]
        skey = next((k for k in sp if k.rsplit('.', 1)[0] == key), None)
        if not skey or not os.path.exists(u['base_path']) or not os.path.exists(u['target_path']):
            continue
        try:
            ours, tgt = elf(u['base_path']), elf(u['target_path'])
        except Exception:
            continue
        for sec, (size, data, syms) in ours.items():
            if sec not in secs_only or sec not in sp[skey] or not syms:
                continue
            a, b = sp[skey][sec]
            if size > b - a:
                tot['skip_bigger'] += 1; continue
            if sec in tgt:
                tdata = tgt[sec][1]
                if data and tdata[:size] != data:
                    tot['skip_bytes'] += 1; continue
            old = [(i, m) for i, m in enumerate(parsed) if m and m.group(2) == sec and a <= int(m.group(3), 16) < b]
            oldnames = {m.group(1) for _, m in old}
            newnames = {n for _, _, n, _ in syms}
            want = sorted(((v, s, n, bind) for v, s, n, bind in syms), key=lambda x: x[0])
            cur = sorted((int(m.group(3), 16) - a, int(re.search(r'size:0x([0-9A-Fa-f]+)', m.group(4)).group(1), 16)
                          if 'size:' in m.group(4) else 0, m.group(1)) for _, m in old)
            if any(bind != 0 and globals_.get(n, 0) - (1 if n in oldnames else 0) > 0 for _, _, n, bind in want):
                tot['skip_global_clash'] += 1; continue
            attrs = {int(m.group(3), 16): m.group(4) for _, m in old}
            oldat = {int(m.group(3), 16): m.group(1) for _, m in old}
            if sec not in ('.bss', '.sbss', '.sbss2'):
                # bytes are compared here, not names: keep dtk's readable name over a compiler @N label
                want = [(v, s, oldat[a + v], 0 if 'scope:local' in attrs[a + v] else 1)
                        if n.startswith('@') and a + v in oldat else (v, s, n, bind) for v, s, n, bind in want]
            if [(v, s, n) for v, s, n, _ in want] == cur:
                continue
            if not u.get('metadata', {}).get('complete'):
                # NonMatching: every existing entry starts where one of ours does, and none of
                # ours crosses the start of the next entry (dtk blobs may be split, not merged)
                starts = sorted(v for v, _, _ in cur)
                ours_at = {v for v, _, _, _ in want}
                if not set(starts) <= ours_at or any(
                        any(v < c < v + s for c in starts) for v, s, _, _ in want):
                    tot['skip_layout'] += 1; continue
                # and ours cover each entry up to alignment padding (else bytes no symbol of
                # ours declares would be credited)
                tol = 8 if sec.startswith(('.s', '.sbss')) else 32
                ends = starts[1:] + [b - a]
                if any(max((v + s for v, s, _, _ in want if c <= v < e), default=c) < e - tol + 1
                       for c, e in zip(starts, ends)):
                    tot['skip_coverage'] += 1; continue
            gone = oldnames - {n for _, _, n, _ in want}
            if any(n in words for n in gone):
                tot['skip_referenced'] += 1; continue
            new = []
            for v, s, n, bind in want:
                at = attrs.get(a + v, 'type:object')
                at = re.sub(r'\s*size:0x[0-9A-Fa-f]+', '', at)
                at = re.sub(r'\s*scope:\w+', '', at)
                at = re.sub(r'\s*data:\w+', '', at) if s and a + v in attrs and 'data:' in at and s % 4 else at
                parts = at.split()
                if not parts or not parts[0].startswith('type:'):
                    parts = ['type:object'] + parts
                parts.insert(1, 'size:0x%X' % s)
                if bind == 0:
                    parts.insert(2, 'scope:local')
                new.append('%s = %s:0x%08X; // %s' % (n, sec, a + v, ' '.join(parts)))
            replace[(sec, a, b)] = ([i for i, _ in old], new)
            tot['sections'] += 1
            tot[sec] += size if sec in ('.bss', '.sbss', '.sbss2') else 0
            tot['bytes'] += size
    print('%s: %d sections to rewrite' % (mod, len(replace)))
    if write and replace:
        nl = '\r\n' if lines and lines[0].endswith('\r') else ''
        drop = set()
        ins = {}
        for (sec, a, b), (idx, new) in replace.items():
            drop.update(idx)
            pos = min(idx) if idx else None
            if pos is None:  # no entries: insert before the first symbol of that section after a
                pos = next((i for i, m in enumerate(parsed) if m and m.group(2) == sec and int(m.group(3), 16) >= b), len(lines))
            ins.setdefault(pos, []).extend(x + nl for x in new)
        out = []
        for i, l in enumerate(lines):
            if i in ins:
                out.extend(ins[i])
            if i not in drop:
                out.append(l)
        open(cdir + '/symbols.txt', 'w', newline='').write('\n'.join(out))
print(dict(tot))
