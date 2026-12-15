#!/usr/bin/env python3
"""Carry a translation patch over to the full-source (--link-all) build.

The decomp reproduces the r3 English release, whose RELs still hold most of
the game's text in Japanese. A later, fuller translation changes the RELs'
data only: it appends new text to .data, repoints relocations from the old
strings to the new ones, and rewrites some bytes in place. In main.dol it
adds one section after the stack (a font hook that draws ASCII, and new
text), points data at it, hooks the font routine fn_8002E5A0, and makes
OSInit start the arena after the new section.

The full-source build has the same objects at other offsets, so a copy byte
for byte doesn't work. This tool finds each object the translation touches
in our build and makes the same change there: in the RELs by its contents
(object bounds from the r3 symbols.txt; several copies are told apart by
expected offset, then by which one our code references), in main.dol by
symbol name through our main.elf.

The font hook branches back into fn_8002E5A0 at fixed offsets, so build with
the original code for that unit: LINK_ALL_ORIG=<file containing
"game/Font.cpp"> sh tools/linkall/regen.sh. Steps: docs/full_source_build.md.

It reads the translated files from your own disc image and writes patched
copies of your own build output. Nothing from the translation goes into the
repository.

usage:
  transplant_text.py --r3 orig/GHEE91/files --translated <dir> --ours build/GHEE91 \\
      --out <dir> [main alone client server]
<dir> holds the translated disc's main.dol, alone.rel, client.rel and server.rel
(start.rel is unchanged). TRANSPLANT_VERBOSE=1 lists strings whose references
were not all repointed.
"""
import argparse, bisect, collections, os, re, struct, sys

SEC_NAMES = {'.text': 1, '.ctors': 2, '.dtors': 3, '.rodata': 4, '.data': 5, '.bss': 6}


class Rel:
    def __init__(self, data):
        self.b = bytearray(data)
        b = self.b
        self.nsec, self.secoff = struct.unpack('>II', b[0xC:0x14])
        self.secs = []
        for i in range(self.nsec):
            o, s = struct.unpack('>II', b[self.secoff + i * 8:self.secoff + i * 8 + 8])
            self.secs.append([o & ~1, s, o & 1])
        self.rel_off, self.imp_off, self.imp_size = struct.unpack('>III', b[0x24:0x30])
        # relocation entries: (file position of the entry, module, section, offset, type, tsec, addend)
        self.relocs = []
        for k in range(self.imp_size // 8):
            mod, off = struct.unpack('>II', b[self.imp_off + k * 8:self.imp_off + k * 8 + 8])
            p, sec, cur = off, None, 0
            while True:
                o, t, s, a = struct.unpack('>HBBI', b[p:p + 8])
                if t == 203:
                    break
                if t == 202:
                    sec, cur = s, 0
                    p += 8
                    continue
                cur += o
                if t != 201:
                    self.relocs.append((p, mod, sec, cur, t, s, a))
                p += 8

    def sec_bytes(self, i):
        o, s, _ = self.secs[i]
        return bytes(self.b[o:o + s])

    def own(self):
        """Relocations against this module's own sections, keyed by site."""
        mid = struct.unpack('>I', self.b[0:4])[0]
        return {(sec, off): (p, t, ts, a) for p, m, sec, off, t, ts, a in self.relocs if m == mid}


def load_objects(symbols_path):
    """r3 object bounds per section from symbols.txt: section -> sorted [(start, size)]."""
    objs = collections.defaultdict(list)
    pat = re.compile(r'^\S+ = (\.\w+):0x([0-9A-Fa-f]+); // .*?size:0x([0-9A-Fa-f]+)')
    for line in open(symbols_path):
        m = pat.match(line)
        if m and m.group(1) in SEC_NAMES:
            objs[SEC_NAMES[m.group(1)]].append((int(m.group(2), 16), int(m.group(3), 16)))
    for k in objs:
        objs[k].sort()
    return objs


class Mapper:
    """Maps an r3 section offset to the same object's offset in our section."""

    def __init__(self, r3sec, oursec, objs, referenced=()):
        self.r3, self.ours, self.objs = r3sec, oursec, objs
        self.referenced = referenced  # offsets our relocations point at
        self.starts = [s for s, _ in objs]
        self.cache = {}
        self.delta = 0  # running guess: ours - r3

    def obj_at(self, off):
        i = bisect.bisect_right(self.starts, off) - 1
        if i >= 0:
            s, n = self.objs[i]
            if s <= off < s + max(n, 1):
                return s, n
        return off, 1

    def map(self, off):
        s, n = self.obj_at(off)
        if s not in self.cache:
            self.cache[s] = self.find(s, n)
        base = self.cache[s]
        return None if base is None else base + (off - s)

    def find(self, s, n):
        key = self.r3[s:s + max(n, 4)]
        if len(key) < 4 or not key.strip(b'\0'):
            return None  # padding or zeros can't be placed by content
        hits = [m.start() for m in re.finditer(re.escape(key), self.ours)]
        if not hits and len(key) > 32:
            # a large object that differs slightly in our build: place it by its head
            hits = [m.start() for m in re.finditer(re.escape(key[:32]), self.ours)]
        if not hits:
            return None
        guess = s + self.delta
        if len(hits) > 1 and guess not in hits:
            # several copies and none where expected: prefer ones our code points at
            hits = [h for h in hits if h in self.referenced] or hits
        best = min(hits, key=lambda h: abs(h - guess))
        if len(hits) == 1 or abs(best - guess) < 0x400:
            self.delta = best - s
        return best


def transplant(r3, tr, ours, objs, log):
    r3own, trown, ourown = r3.own(), tr.own(), ours.own()
    dsec = 5  # .data: the translation appends there
    r3_dsize = r3.secs[dsec][1]
    appended = tr.sec_bytes(dsec)[r3_dsize:]
    # old target -> new target
    retarget = {}
    for site, (p, t, ts, a) in r3own.items():
        new = trown.get(site)
        if new and (new[2], new[3]) != (ts, a):
            prev = retarget.setdefault((ts, a), (new[2], new[3]))
            if prev != (new[2], new[3]):
                log(f'  warning: {ts}:{a:#x} has two new targets')
    refd = collections.defaultdict(set)
    for _, (_, _, ts, a) in ourown.items():
        refd[ts].add(a)
    mappers = {i: Mapper(r3.sec_bytes(i), ours.sec_bytes(i), objs.get(i, []), refd[i]) for i in (4, 5)}
    # where the appended block goes in our .data: keep its alignment mod 32
    o_dsize = ours.secs[dsec][1]
    start = o_dsize + ((r3_dsize - o_dsize) % 32)
    pad = start - o_dsize

    def new_ours(ts, a):
        if ts == dsec and a >= r3_dsize:
            return ts, start + (a - r3_dsize)
        m = mappers.get(ts)
        return (ts, m.map(a)) if m else (ts, None)

    # 1. in-place edits in .rodata and .data
    edits = 0
    missed_edits = 0
    for i in (4, 5):
        a, b = r3.sec_bytes(i), tr.sec_bytes(i)[:r3.secs[i][1]]
        k = 0
        while k < len(a):
            if a[k] == b[k]:
                k += 1
                continue
            j = k
            while j < len(a) and a[j] != b[j]:
                j += 1
            o = mappers[i].map(k)
            if o is None:
                missed_edits += j - k
            else:
                base = ours.secs[i][0]
                ours.b[base + o:base + o + (j - k)] = b[k:j]
                edits += j - k
            k = j
    # 2. repoint our relocations
    target_map = {}
    for (ts, a), (nts, na) in retarget.items():
        _, oa = new_ours(ts, a)
        _, ona = new_ours(nts, na)
        if oa is not None and ona is not None:
            target_map[(ts, oa)] = (nts, ona)
        else:
            log(f'    not found in ours: {ts}:{a:#x} {r3.sec_bytes(ts)[a:a + 24]!r}')
    hit = collections.Counter()
    for p, m, sec, off, t, ts, a in ours.relocs:
        nt = target_map.get((ts, a))
        if nt and m == struct.unpack('>I', ours.b[0:4])[0]:
            struct.pack_into('>BI', ours.b, p + 3, nt[0], nt[1])
            hit[(ts, a)] += 1
    r3refs = collections.Counter((v[2], v[3]) for v in r3own.values() if (v[2], v[3]) in retarget)
    short = []
    for (ts, a), n in r3refs.items():
        _, oa = new_ours(ts, a)
        if hit[(ts, oa)] < n:
            short.append((n - hit[(ts, oa)], ts, a, oa))
    short.sort(reverse=True)
    if os.environ.get('TRANSPLANT_VERBOSE'):
        for d, ts, a, oa in short[:15]:
            log(f'    {d} fewer refs: {ts}:{a:#x} (ours {oa:#x}) {r3.sec_bytes(ts)[a:a + 30]!r}')
    log(f'  {len(retarget)} retargeted strings, {len(target_map)} found in ours, '
        f'{len(hit)} repointed ({sum(hit.values())} references); '
        f'{edits} in-place bytes applied, {missed_edits} not placed; +{len(appended):#x} bytes of text')
    # 3. append the new text to .data and shift what follows it
    o, s, x = ours.secs[dsec]
    ins = o + s
    blob = b'\0' * pad + appended
    n = len(blob)
    n_al = (n + 7) & ~7
    blob += b'\0' * (n_al - n)
    b = ours.b
    b[ins:ins] = blob
    ours.secs[dsec][1] = s + n
    struct.pack_into('>II', b, ours.secoff + dsec * 8, o | x, s + n)
    for i, (so, ss, sx) in enumerate(ours.secs):
        if so and so >= ins and i != dsec:
            struct.pack_into('>I', b, ours.secoff + i * 8, (so + n_al) | sx)
    rel_off, imp_off, imp_size = struct.unpack('>III', b[0x24:0x30])
    struct.pack_into('>II', b, 0x24, rel_off + n_al, imp_off + n_al)
    for k in range(imp_size // 8):
        mod, off = struct.unpack('>II', b[imp_off + n_al + k * 8:imp_off + n_al + k * 8 + 8])
        struct.pack_into('>I', b, imp_off + n_al + k * 8 + 4, off + n_al)
    fix = struct.unpack('>I', b[0x48:0x4C])[0]
    if fix and fix >= ins:
        struct.pack_into('>I', b, 0x48, fix + n_al)
    return bytes(b)


class Dol:
    def __init__(self, data):
        self.b = bytearray(data)
        h = struct.unpack('>18I18I18I', self.b[:216])
        self.secs = [[h[i], h[18 + i], h[36 + i]] for i in range(18)]

    def find(self, addr):
        for o, a, s in self.secs:
            if s and a <= addr < a + s:
                return o + addr - a
        return None

    def word(self, addr):
        return struct.unpack('>I', self.b[self.find(addr):self.find(addr) + 4])[0]


def elf_symbols(elf, nm):
    """name -> address for our main.elf, skipping names defined more than once."""
    import subprocess
    out = subprocess.run([nm, '-S', elf], capture_output=True, text=True, check=True).stdout
    addr = collections.defaultdict(list)
    for line in out.splitlines():
        f = line.split()
        if len(f) >= 3 and f[-2].lower() in 'tdbrgsva':
            addr[f[-1]].append(int(f[0], 16))
    return {k: sorted(v) for k, v in addr.items()}


def r3_symbols(path):
    """sorted [(address, size, name)] for main.dol from symbols.txt."""
    out = []
    pat = re.compile(r'^(\S+) = \.\w+:0x([0-9A-Fa-f]+); // .*?size:0x([0-9A-Fa-f]+)')
    for line in open(path):
        m = pat.match(line)
        if m:
            out.append((int(m.group(2), 16), int(m.group(3), 16), m.group(1)))
    out.sort()
    return out


def transplant_main(r3, tr, ours, r3syms, oursyms, log):
    """Carry the translation's main.dol changes over to our main.dol.

    The translation adds one data section after the stack (its new code and
    text), points data at it, hooks the font routine into it, and has OSInit
    start the arena after it. Everything is placed through symbol names."""
    starts = [a for a, _, _ in r3syms]
    # a name several units use: pair the k-th copy in r3 with our k-th, by address
    count = collections.Counter(name for _, _, name in r3syms)
    nth, seen = [], collections.Counter()
    for _, _, name in r3syms:
        nth.append(seen[name])
        seen[name] += 1
    def ours_of(i):
        name = r3syms[i][2]
        got = oursyms.get(name, [])
        return got[nth[i]] if len(got) == count[name] else None

    def to_ours(addr):
        i = bisect.bisect_right(starts, addr) - 1
        if i < 0:
            return None
        a, n, name = r3syms[i]
        if not a <= addr < a + max(n, 1):
            return None
        o = ours_of(i)
        return None if o is None else o + (addr - a)

    old = {(a, s) for _, a, s in r3.secs if s}
    new = [(o, a, s) for o, a, s in tr.secs if s and (a, s) not in old]
    if len(new) != 1:
        sys.exit(f'main.dol: expected one added section, found {len(new)}')
    no, nbase, nsize = new[0]
    nend = nbase + nsize
    blob = bytearray(tr.b[no:no + nsize])
    # our new section goes where our arena started; OSInit's default arena start
    arena = None
    arena = oursyms['__ArenaLo'][0]
    base = (arena + 31) & ~31
    end = base + nsize
    slot = next(i for i in range(7, 18) if not ours.secs[i][2])

    def rebase(v):
        return v - nbase + base if nbase <= v < nend else None

    def branch_to(at, target):
        return 0x48000000 | ((target - at) & 0x03FFFFFC)

    # 1. code inside the new section: branches back into the game, and lis/addi pairs to itself
    hi = {}
    for k in range(0, nsize, 4):
        w = struct.unpack('>I', blob[k:k + 4])[0]
        at = nbase + k
        op = w >> 26
        if op == 18 and not w & 3:
            t = at + ((w & 0x03FFFFFC) ^ 0x02000000) - 0x02000000
            if not nbase <= t < nend and 0x80003100 <= t < 0x80400000:
                ot = to_ours(t)
                if ot is None:
                    sys.exit(f'main.dol: branch at {at:#x} to {t:#x} has no counterpart')
                struct.pack_into('>I', blob, k, branch_to(base + k, ot))
        elif op == 15 and (w >> 16) & 31 == 0:
            hi[(w >> 21) & 31] = (k, (w & 0xFFFF) << 16)
        elif op == 14 and (w >> 16) & 31 in hi:
            r = (w >> 16) & 31
            hk, h = hi.pop(r)
            v = (h + ((w & 0xFFFF) ^ 0x8000) - 0x8000) & 0xFFFFFFFF
            nv = rebase(v)
            if nv is not None:
                lo = nv & 0xFFFF
                struct.pack_into('>I', blob, hk, (struct.unpack('>I', blob[hk:hk + 4])[0] & 0xFFFF0000) | ((nv + 0x8000) >> 16 & 0xFFFF))
                struct.pack_into('>I', blob, k, (w & 0xFFFF0000) | lo)
    # 2. changed words in the existing sections
    counts = collections.Counter()
    for (o, a, s), (o2, a2, s2) in zip(r3.secs, tr.secs):
        if not s or (a, s) != (a2, s2):
            continue
        is_text = [o, a, s] in r3.secs[:7]
        k = 0
        while k < s:
            x, y = r3.b[o + k:o + k + 4], tr.b[o2 + k:o2 + k + 4]
            if x == y:
                k += 4
                continue
            at = a + k
            oa = to_ours(at)
            if oa is None or ours.find(oa) is None:
                counts['not placed'] += 1
                log(f'    not placed: {at:#x}')
                k += 4
                continue
            w = struct.unpack('>I', y)[0]
            pos = ours.find(oa)
            if is_text:
                op = w >> 26
                if op == 18:
                    t = at + ((w & 0x03FFFFFC) ^ 0x02000000) - 0x02000000
                    w = branch_to(oa, rebase(t))
                elif op == 14 and (w >> 16) & 31 == (w >> 21) & 31:
                    # lis rX,hi; addi rX,rX,lo: OSInit's arena start, moved past the new section
                    v = ((struct.unpack('>I', tr.b[o2 + k - 4:o2 + k])[0] & 0xFFFF) << 16) + ((w & 0xFFFF) ^ 0x8000) - 0x8000
                    prev = struct.unpack('>I', ours.b[pos - 4:pos])[0]
                    if v != nend or prev >> 16 != w >> 16 & 0x3E0 | 0x3C00 or prev & 0xFFFF != (end + 0x8000) >> 16:
                        sys.exit(f'main.dol: unexpected change at {at:#x}')
                    w = (w & 0xFFFF0000) | (end & 0xFFFF)
                struct.pack_into('>I', ours.b, pos, w)
                counts['code'] += 1
            else:
                nv = rebase(w)
                if nv is not None:
                    struct.pack_into('>I', ours.b, pos, nv)
                    counts['pointer'] += 1
                else:
                    ours.b[pos:pos + 4] = y
                    counts['bytes'] += 1
            k += 4
    # 3. add the section
    off = (len(ours.b) + 31) & ~31
    ours.b += b'\0' * (off - len(ours.b)) + blob
    struct.pack_into('>I', ours.b, slot * 4, off)
    struct.pack_into('>I', ours.b, 72 + slot * 4, base)
    struct.pack_into('>I', ours.b, 144 + slot * 4, nsize)
    log(f'  added {nsize:#x} bytes at {base:#x} (section {slot}); arena now starts at {end:#x}; '
        + ', '.join(f'{v} {k}' for k, v in sorted(counts.items())))
    return bytes(ours.b)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--r3', required=True)
    ap.add_argument('--translated', required=True)
    ap.add_argument('--ours', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('modules', nargs='*', default=['main', 'alone', 'client', 'server'])
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    for m in a.modules:
        print(m)
        if m == 'main':
            r3 = Dol(open(os.path.join(a.r3, '..', 'sys', 'main.dol'), 'rb').read())
            tr = Dol(open(os.path.join(a.translated, 'main.dol'), 'rb').read())
            ours = Dol(open(os.path.join(a.ours, 'main.dol'), 'rb').read())
            syms = r3_symbols(os.path.join(root, 'config/GHEE91/symbols.txt'))
            mine = elf_symbols(os.path.join(a.ours, 'main.elf'), os.path.join(root, 'build/binutils/powerpc-eabi-nm'))
            out = transplant_main(r3, tr, ours, syms, mine, print)
            open(os.path.join(a.out, 'main.dol'), 'wb').write(out)
            continue
        r3 = Rel(open(os.path.join(a.r3, m + '.rel'), 'rb').read())
        tr = Rel(open(os.path.join(a.translated, m + '.rel'), 'rb').read())
        ours = Rel(open(os.path.join(a.ours, m, m + '.rel'), 'rb').read())
        if [s[1] for s in r3.secs[:5]] != [s[1] for s in tr.secs[:5]]:
            sys.exit(f'{m}: the translation changes more than .data size; not supported')
        objs = load_objects(os.path.join(root, 'config/GHEE91', m, 'symbols.txt'))
        out = transplant(r3, tr, ours, objs, print)
        open(os.path.join(a.out, m + '.rel'), 'wb').write(out)


if __name__ == '__main__':
    main()
