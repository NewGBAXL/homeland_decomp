#!/usr/bin/env python3
"""inlinedup.py [files...]: find function bodies that open-code an inline helper.

For each source file (default: every .cpp under src/{shared,server,client,alone,
game,start}), collect the inline function bodies the file can see (class-inline
members and `inline` functions, in the file and the project headers it
includes), then slide a window over each non-exact function body in the file and
print the windows that look like a helper's body (object prefixes stripped, the
helper's calls all present, difflib ratio >= 0.86, or MIN=). One line per hit:
`ratio path:line function ~ helper (where the helper is)`.

Each hit is a lead, not a fix: try the call with ptry.py (move the helper above
its first user if it is defined later). ALL=1 also scans exact functions.
Run from the repo root; it reads build/GHEE91/report.json. Slow (about 15 min
for the tree on 12 cores with `xargs -P 12 -n 8`).
"""
import os, re, sys, json, difflib, glob

os.chdir(os.popen('git rev-parse --show-toplevel').read().strip() or '.')
TOK = re.compile(r'[A-Za-z_]\w*|0x[0-9A-Fa-f]+|\d+\.?\d*f?|->|\+\+|--|[-+*/%<>=!&|^]=?|&&|\|\||[{}()\[\];,.?:~]')
KW = {'if', 'else', 'for', 'while', 'return', 'break', 'continue', 'do', 'switch', 'case'}


def strip_comments(t):
    t = re.sub(r'/\*.*?\*/', ' ', t, flags=re.S)
    return re.sub(r'//[^\n]*', '', t)


def norm(tokens):
    # Drop object prefixes (`x->`, `x.`, `this->`) so member uses inside a
    # helper match the open-coded `obj->member` form; keep everything else.
    out = []
    i = 0
    while i < len(tokens):
        t = tokens[i]
        if i + 1 < len(tokens) and tokens[i + 1] in ('->', '.') and re.match(r'[A-Za-z_]', t):
            i += 2
            continue
        if t in ('->', '.'):
            i += 1
            continue
        out.append(t)
        i += 1
    return out


def bodies(text):
    """Yield (header_text, body_text, start) for every top-level-ish brace block
    that looks like a function definition."""
    for m in re.finditer(r'([A-Za-z_][\w:<>,\s\*&~]*?)\b([A-Za-z_~]\w*)\s*\(([^()]*)\)\s*(const\s*)?\{', text):
        name = m.group(2)
        if name in KW or name in ('sizeof',):
            continue
        start = m.end() - 1
        depth = 0
        for j in range(start, len(text)):
            c = text[j]
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    yield m.group(0), name, text[start + 1:j], m.start()
                    break


def includes(path, text, seen):
    for inc in re.findall(r'#include\s+"([^"]+)"', text):
        for base in (os.path.dirname(path), 'include', 'src'):
            p = os.path.normpath(os.path.join(base, inc))
            if os.path.exists(p) and p not in seen:
                seen.add(p)
                try:
                    t = open(p, errors='replace').read()
                except Exception:
                    continue
                yield p, t
                yield from includes(p, t, seen)
                break


def main():
    nonexact = set()
    rep = json.load(open('build/GHEE91/report.json'))
    for u in rep['units']:
        for f in u.get('functions', []):
            s = f.get('fuzzy_match_percent') or 0
            if s < 100:
                nonexact.add(f['name'])
    files = sys.argv[1:] or sorted(glob.glob('src/shared/*.cpp') + glob.glob('src/server/*.cpp') +
                                   glob.glob('src/client/*.cpp') + glob.glob('src/alone/*.cpp') +
                                   glob.glob('src/game/*.cpp'))
    for path in files:
        text = strip_comments(open(path, errors='replace').read())
        helpers = []
        srcs = [(path, text)] + [(p, strip_comments(t)) for p, t in includes(path, text, set())]
        for p, t in srcs:
            for hdr, name, body, pos in bodies(t):
                is_inline = 'inline' in hdr or (p.endswith('.h') and '::' not in hdr) or \
                    (p == path and re.search(r'^\s+\S', t[t.rfind('\n', 0, pos) + 1:pos + 1]) is not None)
                if not is_inline:
                    continue
                toks = norm(TOK.findall(body))
                if len(toks) < 14 or toks.count(';') < 2:
                    continue
                helpers.append((p, name, toks))
        if not helpers:
            continue
        for hdr, name, body, pos in bodies(text):
            # Only functions whose mangled/plain name looks non-exact.
            if not os.environ.get("ALL") and not any(n.startswith(name + '__') or n == name or ('__' + name) in n for n in nonexact if name in n):
                continue
            toks = norm(TOK.findall(body))
            for hp, hname, htoks in helpers:
                if hname == name:
                    continue
                L = len(htoks)
                if len(toks) < L:
                    continue
                # Calls inside the helper should appear in the window.
                calls = {htoks[i] for i in range(L - 1) if htoks[i + 1] == '(' and htoks[i] not in KW}
                best = 0
                for s in range(0, len(toks) - L + 1):
                    w = toks[s:s + L]
                    if calls and not calls <= set(w):
                        continue
                    r = difflib.SequenceMatcher(None, htoks, w, autojunk=False).ratio()
                    if r > best:
                        best = r
                if best >= float(os.environ.get("MIN", "0.86")):
                    line = text[:pos].count('\n') + 1
                    print(f'{best:.2f} {path}:{line} {name} ~ {hname} ({hp})')


main()
