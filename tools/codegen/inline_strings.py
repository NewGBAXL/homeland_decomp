# inline_strings.py <source>...: in a data2c table unit, replace pointer tables
# of named string objects with string literals.
#
#   extern char lbl_2_data_5EE0[18] = "technique_unknown";
#   extern void* const gTechniqueNames[251] = {(void*)&lbl_2_data_5EE0, ...};
# becomes
#   extern const char* const gTechniqueNames[251] = {
#       "technique_unknown",
#       ...
#   };
#
# The units are built with -str reuse: each literal is its own .data object,
# 4-aligned, emitted just before the object whose initializer uses it, and
# identical literals in one unit are merged. So a table is converted only if:
# - every entry points at a string object (char[] or the u32 words data2c
#   writes for Shift-JIS text) holding one string, a NUL and zero padding to the
#   next 4-byte boundary, and nothing else uses that object;
# - its strings are consecutive definitions in the file; a .data table must come
#   straight after them (a .rodata table is moved to where they were);
# - no string occurs twice among the converted ones (merging would drop a copy).
# - the .data order that results (literals where their table now sits) is the
#   original's; tables that break it are skipped.
# An object longer than its string's own padding gets explicit NULs
# ("New Game\0\0\0\0..."): the US build keeps English text in buffers larger than
# the text. Shift-JIS text is written as UTF-8; sjiswrap converts it back.
# Anything else is left alone. Then: ninja, litnames.py <units> (symbols.txt
# names for objdiff), ninja, tools/gate.py.
#
# usage: inline_strings.py <source>...  or  --all
import re, sys

DEF = re.compile(r'^extern (const )?(char|u32|void\*(?: const)?) (\w+)\[(\d+)\] = (.*);\s*$')


def cstr(s):
    """Bytes of a C string literal sequence like "ab\\x82" "c"."""
    out = bytearray()
    for piece in re.findall(r'"((?:[^"\\]|\\.)*)"', s):
        i = 0
        while i < len(piece):
            c = piece[i]
            if c != '\\':
                out += c.encode('latin-1'); i += 1; continue
            n = piece[i + 1]
            if n == 'x':
                m = re.match(r'[0-9A-Fa-f]+', piece[i + 2:])
                out.append(int(m.group(0), 16) & 0xFF); i += 2 + len(m.group(0))
            elif n in '01234567':
                m = re.match(r'[0-7]{1,3}', piece[i + 1:])
                out.append(int(m.group(0), 8)); i += 1 + len(m.group(0))
            else:
                out += {'n': b'\n', 't': b'\t', 'r': b'\r', '0': b'\0', '\\': b'\\',
                        '"': b'"', "'": b"'", 'a': b'\a'}[n]
                i += 2
    return bytes(out)


def obj_bytes(typ, count, init):
    if typ == 'char':
        if not init.startswith('"'):
            return None
        b = cstr(init)
        return b + bytes(count - len(b)) if len(b) <= count else None
    if typ == 'u32':
        if not init.startswith('{'):
            return None
        words = [w.strip() for w in init.strip('{}').split(',') if w.strip()]
        if len(words) != count or not all(re.match(r'^0x[0-9A-Fa-f]+$', w) for w in words):
            return None
        return b''.join(int(w, 16).to_bytes(4, 'big') for w in words)
    return None


def as_literal(b):
    """The literal (without its terminator) that compiles to exactly b: the
    string, then explicit NULs if the object is longer than the string's own
    4-byte padding. None unless b is string + zeros."""
    if b'\0' not in b:
        return None
    s, rest = b.split(b'\0', 1)
    if any(rest) or not s or any(c < 0x20 and c not in (9, 10) for c in s):
        return None
    if not all(0x20 <= c < 0x7F for c in s):
        try:
            s.decode('cp932')
        except UnicodeDecodeError:
            return None
    size, need = (len(b) + 3) // 4 * 4, (len(s) + 1 + 3) // 4 * 4
    return s if size == need else s + bytes(size - 3 - (len(s) + 1))


def render(s):
    """s as a C literal plus a comma. Shift-JIS text is written as UTF-8
    (sjiswrap converts it back for the compiler) when it round-trips; bytes
    that don't are written as escapes."""
    try:
        text = s.decode('cp932')
        if text.encode('cp932') != s:
            text = None
    except UnicodeDecodeError:
        text = None
    out, prev_hex = '"', False
    if text is not None:
        for ch in text:
            esc = {'"': '\\"', '\\': '\\\\', '\n': '\\n', '\t': '\\t', '\0': '\\0'}.get(ch, ch)
            if prev_hex and ch in '0123456789':
                out += '""'
            out += esc
            prev_hex = ch == '\0'
        return out + '",'
    for c in s:
        ch = chr(c)
        if 0x20 <= c < 0x7F:
            if prev_hex and ch in '0123456789abcdefABCDEF':
                out += '""'
            out += {'"': '\\"', '\\': '\\\\'}.get(ch, ch)
            prev_hex = False
        else:
            out += {0: '\\0', 9: '\\t', 10: '\\n'}.get(c) or '\\x%02x' % c
            prev_hex = c not in (9, 10)
    return out + '",'


def convert(path, other_text):
    raw = open(path, 'rb').read()
    crlf = b'\r\n' in raw
    lines = raw.decode('utf-8', 'surrogateescape').replace('\r\n', '\n').split('\n')
    defs = {}  # name -> (line index, const, type, count, init)
    for i, l in enumerate(lines):
        m = DEF.match(l)
        if m:
            defs[m.group(3)] = (i, m.group(1), m.group(2), int(m.group(4)), m.group(5))
    text = '\n'.join(lines)
    from collections import Counter
    words = Counter(re.findall(r'\w+', text))
    uses = {n: words[n] for n in defs}
    plans = []
    for name, (i, const, typ, count, init) in defs.items():
        if not typ.startswith('void*') or not init.startswith('{'):
            continue
        entries = [e.strip() for e in init.strip('{}').split(',')]
        if len(entries) != count:
            continue
        targets = []  # object name, or None for a null entry
        for e in entries:
            m = re.match(r'^\(void\*\)&(\w+)$', e)
            if not m and e != '0':
                break
            targets.append(m.group(1) if m else None)
        else:
            order = list(dict.fromkeys(t for t in targets if t))  # first appearance
            lit = {}
            for t in order:
                d = defs.get(t)
                # declared and defined once here, used only by this table
                if not d or uses[t] != 2 + targets.count(t) or t in other_text:
                    break
                b = obj_bytes(d[2], d[3], d[4])
                s = b is not None and as_literal(b)
                if not s:
                    break
                lit[t] = s
            else:
                lines_used = [defs[t][0] for t in order]
                if not order or lines_used != list(range(lines_used[0], lines_used[0] + len(order))):
                    continue
                if not typ.endswith('const') and i != lines_used[-1] + 1:
                    continue
                plans.append((name, i, typ, count, targets, lit, lines_used))
    # -str reuse merges equal literals: two objects with the same text can't
    # both become literals.
    seen = {}
    for p in plans:
        for s in p[5].values():
            seen[s] = seen.get(s, 0) + 1
    dup = {s for s, n in seen.items() if n > 1}
    plans = [p for p in plans if not dup & set(p[5].values()) or
             print('%s: %s skipped (a string occurs in two objects)' % (path, p[0]))]

    def is_ro(m):
        return bool(m and (m.group(1) or m.group(2).endswith('const')))

    def place(plans):
        """Lay the file out with these tables converted: (lines, .data order)."""
        drop, insert, data = set(), {}, {}
        for name, i, typ, count, targets, lit, lines_used in plans:
            ctype = 'const char* const' if typ.endswith('const') else 'const char*'
            body = ['extern %s %s[%d] = {' % (ctype, name, count)]
            body += ['    ' + (render(lit[t]) if t else '0,') for t in targets]
            body.append('};')
            drop.update(lines_used); drop.add(i)
            insert[lines_used[0]] = (body, typ.endswith('const'), i)
            # literals go out in initializer order (repeats merged), then a
            # .data table itself
            data[lines_used[0]] = list(dict.fromkeys(x for x in targets if x)) + \
                ([] if typ.endswith('const') else [name])
        # Blocks sorted by position; a converted table sits where its strings
        # were. .rodata objects must keep their order, so a later .rodata
        # definition that would now come before a moved table moves down after it.
        blocks = []  # [pos, seq, lines, is_rodata, original line, .data objects]
        for j, l in enumerate(lines):
            if j in insert:
                body, ro, i = insert[j]
                blocks.append([j, j, body, ro, i, data[j]])
            elif j not in drop:
                m = DEF.match(l)
                blocks.append([j, j, [l], is_ro(m), j, [m.group(3)] if m and not is_ro(m) else []])
        last, last_seq = -1, -1
        for b in sorted((b for b in blocks if b[3]), key=lambda b: b[4]):
            if b[0] < last:
                b[0], b[1] = last, last_seq + 0.001
            last, last_seq = b[0], b[1]
        blocks.sort(key=lambda b: (b[0], b[1]))
        return [l for b in blocks for l in b[2]], [n for b in blocks for n in b[5]]

    # .data must keep its order: drop the first table whose literals land out of
    # place, until none do.
    want = [n for n, d in sorted(defs.items(), key=lambda kv: kv[1][0])
            if not is_ro(DEF.match(lines[d[0]]))]
    while plans:
        out, got = place(plans)
        if got == want:
            break
        k = next(j for j, (a, b) in enumerate(zip(got, want)) if a != b)
        bad = next((p for p in plans if got[k] in p[5] or got[k] == p[0] or want[k] in p[5]), plans[0])
        print('%s: %s skipped (.data order)' % (path, bad[0]))
        plans.remove(bad)
    if not plans:
        return 0
    done = [(p[0], p[2], 'const char* const' if p[2].endswith('const') else 'const char*', p[4]) for p in plans]
    text = '\n'.join(out)
    for name, typ, ctype, targets in done:
        for t in set(x for x in targets if x):
            text = re.sub(r'^extern (?:char|u32) %s\[\d+\];\n' % t, '', text, flags=re.M)
        text = re.sub(r'^extern %s %s\[' % (re.escape(typ), name), 'extern %s %s[' % (ctype, name), text, flags=re.M)
        print('%s: %s (%d entries)' % (path, name, len(targets)))
    if crlf:
        text = text.replace('\n', '\r\n')
    open(path, 'wb').write(text.encode('utf-8', 'surrogateescape'))
    return len(done)


if __name__ == '__main__':
    # usage: inline_strings.py <source>...  (or --all for every file under src/)
    import glob, os
    from collections import Counter
    files = [f for f in glob.glob('src/**/*.*', recursive=True) + glob.glob('include/**/*.*', recursive=True)
             if os.path.isfile(f)]
    words = {f: Counter(re.findall(r'\w+', open(f, encoding='latin-1').read())) for f in files}
    total = Counter()
    for c in words.values():
        total.update(c)
    paths = [f for f in files if f.startswith('src/')] if sys.argv[1:] == ['--all'] else sys.argv[1:]
    for path in paths:
        own = words.get(path, Counter())
        # names some other file uses
        convert(path, {w for w in own if total[w] > own[w]})
