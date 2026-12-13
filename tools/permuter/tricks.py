#!/usr/bin/env python3
# tricks.py [-j N] [--apply] [--rounds N] [--only t1,t2] [--keep-gains] [--min PCT] <source-or-unit-regex> ...
#
# Applies a library of known source rewrites (the "tricks" from docs/permuter.md and the
# decomp notes) at every site inside every non-exact function of the selected sources, scores
# each variant in parallel with pscore.py (all modules sharing the source, tree untouched), and
# keeps a variant only if it makes some function exact and lowers nothing in any module.
# Greedy: each round applies the best winner, rescores, and searches again.
#
# Arguments: source paths (src/shared/X.cpp) or regexes matched against source paths.
# --apply writes winners to the source files (otherwise it only reports).
# --keep-gains also accepts strict improvements with no losses (not just new exact functions).
# Winners using __typeof__ (trick 'name_arg') must have the real type written in before landing.
# Always finish with the full gate (ninja; 5 sha1 OK; no drops): units that #include a source
# without being pure wrappers are not scored here.
import os, re, sys, json, time
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore

ID = r'[A-Za-z_]\w*'
SIMPLE = r'(?:[A-Za-z_][\w]*(?:(?:->|\.)[A-Za-z_]\w*|\[[^\[\]\n]{1,20}\])*|-?0x[0-9A-Fa-f]+|-?\d+)'


def sub_each(body, pat, repl, flags=0):
    """One variant per match of pat, replacing only that match."""
    out = []
    for m in re.finditer(pat, body, flags):
        r = repl(m) if callable(repl) else m.expand(repl)
        if r is None or r == m.group(0):
            continue
        out.append(body[:m.start()] + r + body[m.end():])
    return out


def matching_paren(s, i):
    """Index of the ')' matching the '(' at s[i]."""
    depth = 0
    for j in range(i, len(s)):
        if s[j] == '(':
            depth += 1
        elif s[j] == ')':
            depth -= 1
            if depth == 0:
                return j
        elif s[j] in ';{}':
            return -1
    return -1


def matching_brace(s, i):
    depth = 0
    for j in range(i, len(s)):
        if s[j] == '{':
            depth += 1
        elif s[j] == '}':
            depth -= 1
            if depth == 0:
                return j
    return -1


# ---- tricks: each takes a function body (text) and returns variant bodies ----

def t_ret_ternary(b):
    # return X != 0;  ->  return X ? 1 : 0;   (int-returning: avoids a clrlwi)
    v = sub_each(b, r'return ([^;\n?]+?) != 0;', r'return \1 ? 1 : 0;')
    v += sub_each(b, r'return ([^;\n?]+?) == 0;', r'return \1 ? 0 : 1;')
    v += sub_each(b, r'return ([^;\n?]+?) ([!=]=|[<>]=?) ([^;\n?]+?);',
                  lambda m: None if m.group(3) == '0' else 'return %s %s %s ? 1 : 0;' % m.groups())
    return v


def t_not_eq0(b):
    v = sub_each(b, r'(?<=[(&|] )!(%s)(?=[ )])|(?<=\()!(%s)(?=[ )])' % (SIMPLE, SIMPLE),
                 lambda m: '%s == 0' % (m.group(1) or m.group(2)))
    v += sub_each(b, r'\b(%s) == 0\b' % SIMPLE, r'!\1')
    v += sub_each(b, r'\b(%s) != 0\b' % SIMPLE, r'\1')
    return v


def t_half(b):
    v = sub_each(b, r'\* 0\.5f\b', '/ 2.0f')
    v += sub_each(b, r'/ 2\.0f\b', '* 0.5f')
    return v


def t_swap_cmp(b):
    return sub_each(b, r'(?<![\w.>\]])(%s) (==|!=) (%s)(?![\w(\[.-])' % (SIMPLE, SIMPLE),
                    lambda m: '%s %s %s' % (m.group(3), m.group(2), m.group(1)))


def t_compound(b):
    v = sub_each(b, r'^(\s*)(%s) ([-+*|&^]|<<|>>)= ([^;\n]+);' % SIMPLE,
                 lambda m: '%s%s = %s %s %s;' % (m.group(1), m.group(2), m.group(2), m.group(3), m.group(4)), re.M)
    v += sub_each(b, r'^(\s*)(%s) = \2 ([-+*|&^]|<<|>>) ([^;\n]+);' % SIMPLE,
                  lambda m: '%s%s %s= %s;' % (m.group(1), m.group(2), m.group(3), m.group(4)), re.M)
    return v


def t_widen_local(b):
    # u8/s8/u16/s16/bool local -> int (and the reverse for int locals)
    v = sub_each(b, r'^(\s+)(u8|s8|u16|s16|bool|BOOL) (%s)( = |;)' % ID, r'\1int \3\4', re.M)
    v += sub_each(b, r'^(\s+)int (%s)( = |;)' % ID, r'\1u8 \2\3', re.M)
    v += sub_each(b, r'^(\s+)int (%s)( = |;)' % ID, r'\1s16 \2\3', re.M)
    return v


def t_const_local(b):
    v = sub_each(b, r'^(\s+)(%s\*+) (%s) = ' % (ID, ID), r'\1\2 const \3 = ', re.M)
    v += sub_each(b, r'^(\s+)(%s) (%s) = ' % (ID, ID),
                  lambda m: None if m.group(2) in ('return', 'const', 'else') else '%sconst %s %s = ' % m.groups(), re.M)
    return v


def t_for_decl(b):
    out = []
    for m in re.finditer(r'^(\s*)for \((%s) (%s) = ' % (ID, ID), b, re.M):
        ind, ty, nm = m.groups()
        out.append(b[:m.start()] + '%s%s %s;\n%sfor (%s = ' % (ind, ty, nm, ind, nm) + b[m.end():])
    return out


def t_swap_decl(b):
    # swap two adjacent local declaration lines
    out = []
    lines = b.split('\n')
    dec = re.compile(r'^\s+(?:const )?%s[\s*&]+(?:const )?%s(?: = [^;]*)?;\s*$' % (ID, ID))
    for i in range(1, len(lines) - 1):
        if dec.match(lines[i]) and dec.match(lines[i + 1]) and not lines[i].strip().startswith('return'):
            n = list(lines); n[i], n[i + 1] = n[i + 1], n[i]
            out.append('\n'.join(n))
    return out


def t_split_and(b):
    # if (A && B) { ... }  ->  if (A) { if (B) { ... } }   (only without else)
    out = []
    for m in re.finditer(r'^(\s*)if \(', b, re.M):
        p = m.end() - 1
        q = matching_paren(b, p)
        if q < 0 or b[q + 1:q + 3] != ' {':
            continue
        cond = b[p + 1:q]
        # top-level && split
        depth = 0; cut = -1
        for i, c in enumerate(cond):
            if c == '(':
                depth += 1
            elif c == ')':
                depth -= 1
            elif depth == 0 and cond[i:i + 4] == ' && ' and '||' not in cond:
                cut = i
                break
        if cut < 0:
            continue
        e = matching_brace(b, q + 2)
        if e < 0 or re.match(r'\s*else\b', b[e + 1:]):
            continue
        ind = m.group(1).lstrip('\n')
        a, c2 = cond[:cut], cond[cut + 4:]
        out.append(b[:m.start()] + '%sif (%s) {\n%sif (%s) {' % (m.group(1), a, ind, c2) + b[q + 3:e] + '}\n' + ind + '}' + b[e + 1:])
    return out


def t_name_arg(b):
    # g(..., f(x), ...)  ->  __typeof__(f(x)) tN = f(x); g(..., tN, ...)   (statement-level calls only)
    out = []
    for m in re.finditer(r'^(\s*)((?:if \(!?)?(?:%s(?:->|\.))*%s)\(' % (ID, ID), b, re.M):
        ind = m.group(1)
        p = m.end() - 1
        q = matching_paren(b, p)
        if q < 0:
            continue
        args = b[p + 1:q]
        for am in re.finditer(r'(?:(?<=\()|(?<=, ))((?:%s(?:->|\.))*%s)\(' % (ID, ID), b[p:q + 1]):
            s = p + am.start(1)
            pp = p + am.end() - 1
            qq = matching_paren(b, pp)
            if qq < 0 or qq > q:
                continue
            call = b[s:qq + 1]
            if '\n' in call or len(call) > 120:
                continue
            ln = b.rfind('\n', 0, m.start(2)) + 1
            new = b[:ln] + '%s__typeof__(%s) tmp_ = %s;\n' % (ind.lstrip('\n'), call, call) + b[ln:s] + 'tmp_' + b[qq + 1:]
            out.append(new)
    return out


WRAPS = {
    'wrap_call': 'template <class T> static inline T TrkId_(T v) { return v; }\n',
    'wrap_ccall': 'template <class T> static inline const T TrkC_(const T v) { return v; }\n',
}


def _wrap_calls(b, prelude, name):
    # wrap one call expression (an argument, an initializer or a return value) in an identity inline
    out = []
    for m in re.finditer(r'(?:(?<=\()|(?<=, )|(?<== )|(?<=return ))((?:%s(?:->|\.))*%s)\(' % (ID, ID), b):
        if m.group(1) in ('if', 'while', 'for', 'switch', 'return', 'sizeof', '__typeof__'):
            continue
        q = matching_paren(b, m.end() - 1)
        if q < 0 or '\n' in b[m.start():q]:
            continue
        out.append(prelude + b[:m.start()] + name + '(' + b[m.start():q + 1] + ')' + b[q + 1:])
    return out


def t_wrap_call(b):
    return _wrap_calls(b, WRAPS['wrap_call'], 'TrkId_')


def t_wrap_ccall(b):
    return _wrap_calls(b, WRAPS['wrap_ccall'], 'TrkC_')


WRAPS['wrap_rd'] = 'template <class T> static inline T TrkRd_(T& v) { return v; }\n'
_LHS = re.compile(r'\s*(=[^=]|\+\+|--|[-+*/|&^%]=|<<=|>>=)')


def _wrap_at(b, spans, name, prelude):
    out = []
    for s, e in spans:
        out.append(prelude + b[:s] + name + '(' + b[s:e] + ')' + b[e:])
    return out


def _member_spans(b):
    """(start, end) of each member-read chain (a->b, a.b.c, this->m) and implicit mField read in the body."""
    i = b.find('{')
    spans = set()
    for m in re.finditer(r'(?<![\w.>&])((?:this|%s)(?:(?:->|\.)%s)+)(?![\w(\[])' % (ID, ID), b[i:]):
        s, e = i + m.start(1), i + m.end(1)
        if _LHS.match(b[e:e + 4]) or b[s - 1:s] == '&' or b[e:e + 2] in ('->', '.'):
            continue
        if re.match(r'\d', b[s:e]):
            continue
        spans.add((s, e))
    for m in re.finditer(r'(?<![\w.>])(m[A-Z]\w*)\b(?!\s*\()', b[i:]):
        s, e = i + m.start(1), i + m.end(1)
        if _LHS.match(b[e:e + 4]) or b[s - 1:s] == '&' or re.match(r'\s*(\.|->|\[)', b[e:e + 3]):
            continue
        spans.add((s, e))
    return sorted(spans)


def t_wrap_member_rd(b):
    return _wrap_at(b, _member_spans(b), 'TrkRd_', WRAPS['wrap_rd'])


def t_wrap_member_id(b):
    return _wrap_at(b, _member_spans(b), 'TrkId_', WRAPS['wrap_call'])


def t_wrap_arg(b):
    # wrap each non-trivial call argument (not a literal, a plain name, or an address) by value
    i = b.find('{')
    spans = []
    for m in re.finditer(r'(%s)\s*\(' % ID, b[i:]):
        if m.group(1) in ('if', 'while', 'for', 'switch', 'return', 'sizeof', '__typeof__') or m.group(1).startswith('Trk'):
            continue
        p = i + m.end() - 1
        q = matching_paren(b, p)
        if q < 0:
            continue
        depth, a0 = 0, p + 1
        for k in range(p + 1, q + 1):
            c = b[k]
            if c in '([':
                depth += 1
            elif c in ')]':
                if depth == 0:
                    spans.append((a0, k))
                depth -= 1
            elif c == ',' and depth == 0:
                spans.append((a0, k))
                a0 = k + 1
    out = []
    for s, e in spans:
        a = b[s:e]
        s2 = s + len(a) - len(a.lstrip())
        e2 = s + len(a.rstrip())
        a = b[s2:e2]
        if not a or '\n' in a or a.startswith('&') or re.fullmatch(r'-?(0x[0-9A-Fa-f]+|\d+(\.\d*)?f?|\w+|"[^"]*")', a):
            continue
        out += _wrap_at(b, [(s2, e2)], 'TrkId_', WRAPS['wrap_call'])
        out += _wrap_at(b, [(s2, e2)], 'TrkC_', WRAPS['wrap_ccall'])
    return out


def t_name_member(b):
    # if (a->b == x)  ->  __typeof__(a->b) tmp_ = a->b; if (tmp_ == x)   (HasMap: a named s16 local)
    out = []
    for m in re.finditer(r'^([ \t]*)if \(', b, re.M):
        if b[max(0, m.start() - 6):m.start()].strip().endswith('else'):
            continue
        p = m.end() - 1
        q = matching_paren(b, p)
        if q < 0:
            continue
        cond = b[p + 1:q]
        for mm in re.finditer(r'(?<![\w.>&])((?:\(\*%s\)|this|%s)(?:(?:->|\.)%s)+)(?![\w(\[])' % (ID, ID, ID), cond):
            e = mm.group(1)
            if _LHS.match(cond[mm.end(1):mm.end(1) + 4]):
                continue
            s = p + 1 + mm.start(1)
            new = (b[:m.start()] + '%s__typeof__(%s) tmp_ = %s;\n' % (m.group(1), e, e) +
                   b[m.start():s] + 'tmp_' + b[s + len(e):])
            out.append(new)
    return out


def t_ternary_if(b):
    # return c ? a : b;  ->  if (c) { return a; } return b;
    def r(m):
        ind = m.group(1).split('\n')[-1]
        lead = m.group(1)[:len(m.group(1)) - len(ind)]
        return '%s%sif (%s) {\n%s    return %s;\n%s}\n%sreturn %s;' % (
            lead, ind, m.group(2), ind, m.group(3), ind, ind, m.group(4))
    return sub_each(b, r'^([ \t]*)return ([^;?\n]+?) \? ([^;:\n]+?) : ([^;\n]+);', r, re.M)


TRICKS = [('ret_ternary', t_ret_ternary), ('not_eq0', t_not_eq0), ('half', t_half), ('swap_cmp', t_swap_cmp),
          ('compound', t_compound), ('widen_local', t_widen_local), ('const_local', t_const_local),
          ('for_decl', t_for_decl), ('swap_decl', t_swap_decl), ('split_and', t_split_and), ('name_arg', t_name_arg),
          ('wrap_call', t_wrap_call), ('wrap_ccall', t_wrap_ccall), ('ternary_if', t_ternary_if),
          ('wrap_member_rd', t_wrap_member_rd), ('wrap_member_id', t_wrap_member_id), ('wrap_arg', t_wrap_arg), ('name_member', t_name_member)]


MIN_PCT = 0.0


def variants(src, base, only):
    """[(trick, function, full text)] for every non-exact function of the source (at least MIN_PCT)."""
    bad = set()
    for u, fs in base.items():
        for f, p in fs.items():
            if MIN_PCT <= p < 100:
                bad.add(f)
    spans = {}
    for sym in bad:
        nm = pscore.demangle(sym)
        if nm:
            for a, e in pscore.find_defs(src.text, nm):
                spans[(a, e)] = nm
    out = []
    seen = set()
    for (a, e), nm in sorted(spans.items()):
        body = src.text[a:e]
        for tn, fn in TRICKS:
            if only and tn not in only:
                continue
            try:
                vs = fn(body)
            except Exception as ex:
                print('  trick %s failed on %s: %s' % (tn, nm, ex))
                continue
            for v in vs:
                for pre in WRAPS.values():  # the wrapper template is already in the file
                    if v.startswith(pre) and pre in src.text:
                        v = v[len(pre):]
                t = src.text[:a] + v + src.text[e:]
                if t not in seen:
                    seen.add(t)
                    out.append((tn, nm, t))
    return out


def run_source(path, jobs, apply, rounds, only, keep_gains, log):
    src = pscore.Source(path)
    if not src.units:
        return []
    base = src.score(src.text)
    if base is None:
        log('%s: base does not compile' % path)
        src.close()
        return []
    wins = []
    for rnd in range(rounds):
        vs = variants(src, base, only)
        if not vs:
            break
        with ThreadPoolExecutor(jobs) as ex:
            res = list(ex.map(lambda v: src.score(v[2]), vs))
        best = None
        for (tn, nm, t), r in zip(vs, res):
            if r is None:
                continue
            gains, losses, exact = pscore.compare(base, r)
            if losses or not gains:
                continue
            if not exact and not keep_gains:
                continue
            key = (len(exact), sum(q - p for _, _, p, q in gains))
            if best is None or key > best[0]:
                best = (key, tn, nm, t, r, exact, gains)
        if not best:
            break
        key, tn, nm, t, r, exact, gains = best
        log('%s: [%s] %s -> %s' % (path, tn, nm, ', '.join('%s %s %.1f->%.1f' % (u.split('/')[0], s[:40], p, q) for u, s, p, q in gains)))
        wins.append({'source': path, 'trick': tn, 'function': nm, 'exact': [(u, s) for u, s, _, _ in exact],
                     'gains': [(u, s, p, q) for u, s, p, q in gains]})
        src.text = t
        base = r
        if apply:
            src.write(t)
    src.close()
    return wins


def main():
    global MIN_PCT
    args = sys.argv[1:]
    jobs, apply, rounds, only, keep = os.cpu_count() or 4, False, 6, None, False
    pats = []
    while args:
        a = args.pop(0)
        if a == '-j': jobs = int(args.pop(0))
        elif a == '--apply': apply = True
        elif a == '--rounds': rounds = int(args.pop(0))
        elif a == '--only': only = set(args.pop(0).split(','))
        elif a == '--keep-gains': keep = True
        elif a == '--min': MIN_PCT = float(args.pop(0))
        else: pats.append(a)
    bysrc = pscore.units_by_source()
    rep = pscore.report()
    srcs = []
    for sp, us in sorted(bysrc.items()):
        if not any(sp == p or re.search(p, sp) for p in pats):
            continue
        if not os.path.exists(os.path.join(pscore.ROOT, sp)) or not sp.endswith(('.cpp', '.c')):
            continue
        if any(MIN_PCT <= p < 100 for u in us for p in rep.get(u['name'], {}).values()):
            srcs.append(sp)
    print('sources', len(srcs), flush=True)
    t0 = time.time()
    allw = []
    for i, sp in enumerate(srcs):
        allw += run_source(sp, jobs, apply, rounds, only, keep, lambda s: print(s, flush=True))
        if (i + 1) % 10 == 0:
            print('-- %d/%d sources, %d wins, %.0fs' % (i + 1, len(srcs), len(allw), time.time() - t0), flush=True)
    out = os.path.join(pscore.ROOT, 'build/scratch/tricks_last.json')
    json.dump(allw, open(out, 'w'), indent=1)
    print('done: %d wins (%d new exact functions) in %.0fs; %s' % (
        len(allw), sum(len(w['exact']) for w in allw), time.time() - t0, out))


if __name__ == '__main__':
    main()
