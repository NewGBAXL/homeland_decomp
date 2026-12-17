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


_CMP_BEFORE = re.compile(r'(?:[(,?:]|&&|\|\||(?<![=!<>])=|\breturn)\s*$')
_CMP_AFTER = re.compile(r'^\s*(?:[),?:;]|&&|\|\|)')


def t_swap_cmp(b):
    # Swap only when both operands are whole: `a + b == c`, `++x == y`, `*p == y`
    # or `a == b + 1` would otherwise be rewritten into a different comparison.
    def swap(m):
        if not _CMP_BEFORE.search(m.string[max(0, m.start() - 16):m.start()]):
            return None
        if not _CMP_AFTER.match(m.string[m.end():m.end() + 4]):
            return None
        return '%s %s %s' % (m.group(3), m.group(2), m.group(1))
    return sub_each(b, r'(?<![\w.>\]])(%s) (==|!=) (%s)(?![\w(\[.-])' % (SIMPLE, SIMPLE), swap)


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


def t_swap_stmt(b):
    # swap two adjacent simple statements (assignments or calls) at the same indentation
    out = []
    lines = b.split('\n')
    st = re.compile(r'^(\s+)(?!return\b|break\b|continue\b|if\b|else\b|for\b|while\b|case\b|default\b|goto\b)[^{};/]*[^{};\s]\s*;\s*$')
    for i in range(1, len(lines) - 1):
        a, c = st.match(lines[i]), st.match(lines[i + 1])
        if a and c and a.group(1) == c.group(1) and _independent(lines[i], lines[i + 1]):
            n = list(lines); n[i], n[i + 1] = n[i + 1], n[i]
            out.append('\n'.join(n))
    return out


_KEYWORDS = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'int', 'u8', 's8', 'u16', 's16', 'u32', 's32', 'f32',
             'const', 'void', 'char', 'bool', 'unsigned', 'signed', 'short', 'long', 'float', 'double'}


def _lhs(s):
    """The assignment target text of a simple statement ('' if none), ++/-- included."""
    s = s.strip().rstrip(';').strip()
    m = re.match(r'^(.*?)\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)', s)
    if m:
        lhs = m.group(1).strip()
        dm = re.match(r'^(?:const\s+)?[A-Za-z_][\w:<>]*[\s*&]+([A-Za-z_]\w*)$', lhs)  # declaration
        return dm.group(1) if dm else lhs
    m = re.match(r'^(?:\+\+|--)?\s*(.*?)\s*(?:\+\+|--)?$', s)
    return m.group(1) if m and re.search(r'\+\+|--', s) else ''


def _conflict(lhs, other, other_lhs):
    """Does writing lhs interfere with a statement whose text is other?"""
    if not lhs:
        return False
    base = re.match(r'[*&(\s]*([A-Za-z_]\w*)', lhs)
    base = base.group(1) if base else lhs
    path = re.sub(r'\s+', '', lhs)
    o = re.sub(r'\s+', '', other)
    if path in o:
        return True
    # the base used as a whole object (not just another member of it)
    for m in re.finditer(r'(?<![\w.>])%s\b(?!\s*(?:\.|->)\s*[A-Za-z_])' % re.escape(base), other):
        return True
    if '->' in lhs or lhs.lstrip().startswith('*') or '[' in lhs:
        # stores through pointers or arrays may alias the other's pointer stores/loads
        if other_lhs and ('->' in other_lhs or other_lhs.lstrip().startswith('*') or '[' in other_lhs):
            return True
        if re.search(r'->|\*\s*\(|\[', other.split('=', 1)[-1] if other_lhs else other):
            return True
    # a pointer base read on the other side of an assignment to the same base's members
    return False


def _independent(x, y):
    """True if swapping two simple statements cannot change what they do: neither writes a name
    the other mentions, they do not both call functions (side-effect order), and neither is a
    store through a FIFO/volatile-looking target or a constructor declaration."""
    for s in (x, y):
        if re.search(r'FIFO|volatile|GX', s) or re.match(r'^\s*[A-Za-z_][\w:<>]*\s+[A-Za-z_]\w*\s*\(', s):
            return False
    calls = [bool(re.search(r'[A-Za-z_]\w*\s*\((?!\s*(?:u8|s8|u16|s16|u32|s32|int|f32|[A-Z]\w*)\s*\*?\s*\))', s)) for s in (x, y)]
    if calls[0] and calls[1]:
        return False
    lx, ly = _lhs(x), _lhs(y)
    if _conflict(lx, y, ly) or _conflict(ly, x, lx):
        return False
    if (calls[0] and ly) or (calls[1] and lx):
        # a call may read or write any global or member the other statement writes
        return False
    return True


# ---- file-level tricks: take (full text, [(a, e)] spans of the non-exact functions), return full texts ----

def _in_extern_c(text, pos):
    """Is pos inside an extern "C" { } block, or on an extern "C" declaration line?"""
    ls = text.rfind('\n', 0, pos) + 1
    if text[ls:pos + 40].lstrip().startswith('extern "C"'):
        return True
    depth = 0
    for m in re.finditer(r'extern "C"\s*\{|\{|\}', text[:pos]):
        pass
    stack = []
    for m in re.finditer(r'extern "C"\s*\{|\{|\}', text[:pos]):
        if m.group(0) == '}':
            if stack:
                stack.pop()
        else:
            stack.append(m.group(0).startswith('extern'))
    return any(stack)


def path_is_cpp(text):
    # C sources have no C++ mangling; a heuristic, since the trick sees only the text
    return bool(re.search(r'\bclass\b|\bextern "C"|::|\btemplate\b|\bnamespace\b', text))


def ft_decl_widen(text, spans):
    # widen one narrow parameter (s8/u8/s16/u16/bool) of a function *declaration* (ends in ';')
    # that a non-exact function calls: a caller-side view, as CPlayer.cpp declares the callee
    called = set()
    for a, e in spans:
        called |= set(re.findall(r'\b(%s)\s*\(' % ID, text[a:e]))
    out = []
    for m in re.finditer(r'^[^\n;{}]*?\b(%s)\s*\(([^()\n]*)\)\s*;' % ID, text, re.M):
        if m.group(1) not in called or 'return' in m.group(0):
            continue
        # file-scope declarations of game functions only: not class members (indented or
        # virtual), not SDK/library prototypes, whose real types are known
        if m.group(0)[:1].isspace() or 'virtual' in m.group(0) or re.match(SDK_PREFIX, m.group(1)):
            continue
        # C++ declarations mangle their parameter types: widening one names another function
        # (objdiff ignores relocation names, so only the link would notice). extern "C" only.
        if not _in_extern_c(text, m.start()) and not text.lstrip().startswith('#') and path_is_cpp(text):
            continue
        ps, pe = m.start(2), m.end(2)
        for pm in re.finditer(r'(?:(?<=\()|(?<=, )|^)(const )?(s8|u8|s16|u16|bool)(?= \w+|$|,)', text[ps:pe]):
            s, e = ps + pm.start(2), ps + pm.end(2)
            out.append(text[:s] + 'int' + text[e:])
    return out


_RTYPES = ['int', 'u8', 's8', 'u16', 's16', 'bool', 'u32', 's32', 'BOOL']


def ft_ret_type(text, spans):
    # change the return type of a function that is non-exact or called by one, in every
    # declaration and definition in the file (return types are not mangled: link-safe)
    names = set()
    for a, e in spans:
        body = text[a:e]
        names |= set(re.findall(r'\b(%s)\s*\(' % ID, body))
        m = re.match(r'[^(]*?\b(%s)\s*\(' % ID, body)
        if m:
            names.add(m.group(1))
    names -= {'if', 'while', 'for', 'switch', 'return', 'sizeof'}
    out = []
    for nm in sorted(names):
        if re.match(SDK_PREFIX, nm):
            continue
        pat = re.compile(r'^([ \t]*(?:static |inline |virtual |extern "C" )*)(%s)(\s+(?:%s::)?%s\s*\()' %
                         ('|'.join(_RTYPES), ID, re.escape(nm)), re.M)
        hits = list(pat.finditer(text))
        if not hits or len({h.group(2) for h in hits}) != 1:
            continue
        cur = hits[0].group(2)
        for new in _RTYPES:
            if new == cur or new in ('BOOL', 's32', 'u32') and cur not in ('int', 'BOOL', 's32', 'u32'):
                continue
            out.append(pat.sub(lambda m: m.group(1) + new + m.group(3), text))
    return out


_PRAGMAS = ['optimization_level 0', 'optimization_level 1', 'optimization_level 2', 'optimization_level 3',
            'opt_common_subs off', 'opt_propagation off', 'opt_dead_assignments off', 'opt_loop_invariants off',
            'opt_lifetimes off', 'scheduling off', 'peephole off',
            # pairs seen in the needed blocks
            'opt_loop_invariants off\n#pragma opt_common_subs off', 'optimization_level 0\n#pragma scheduling off',
            'optimization_level 2\n#pragma opt_propagation off', 'opt_propagation off\n#pragma peephole off',
            'opt_propagation off\n#pragma opt_loop_invariants off']


def ft_pragma(text, spans):
    # wrap a non-exact function that has no pragma block in `#pragma push / <one optimizer
    # pragma> / ... / #pragma pop` (pragma_audit.py: 182 of 209 existing blocks are needed,
    # so the original was built with per-function optimizer settings)
    out = []
    for a, e in spans:
        before = text[:a].rstrip('\n').rsplit('\n', 3)
        if any(l.strip().startswith('#pragma') for l in before[1:]):
            continue
        pre = text.rfind('\n#pragma push', 0, a)
        if pre >= 0 and text.rfind('\n#pragma pop', 0, a) < pre:
            continue  # inside an open block
        for pr in _PRAGMAS:
            out.append(text[:a] + '#pragma push\n#pragma %s\n' % pr + text[a:e] + '#pragma pop\n' + text[e:])
    return out


def ft_pragma_alt(text, spans):
    # a non-exact function inside an existing `#pragma push` block: replace each optimizer
    # pragma of the block with every other one, or add one more
    opt = re.compile(r'^#pragma\s+(optimization_level|opt_\w+|scheduling|peephole)\b.*$', re.M)
    singles = [p for p in _PRAGMAS if '\n' not in p]
    out = []
    for a, e in spans:
        pre = text.rfind('\n#pragma push', 0, a)
        if pre < 0 or text.rfind('\n#pragma pop', 0, a) > pre:
            continue
        head_end = pre + 1
        while text.startswith('#pragma', head_end):
            head_end = text.find('\n', head_end) + 1
        head = text[pre + 1:head_end]
        cur = [m.group(0) for m in opt.finditer(head)]
        if not cur:
            continue
        for c in cur:
            for p in singles:
                if '#pragma ' + p != c.split('//')[0].strip():
                    out.append(text[:pre + 1] + head.replace(c, '#pragma ' + p, 1) + text[head_end:])
        for p in singles:
            if '#pragma ' + p not in head:
                out.append(text[:head_end] + '#pragma %s\n' % p + text[head_end:])
    return out


SDK_PREFIX = r'(?:GX|OS|DVD|PAD|VI|AI|AR|ARQ|CARD|DSP|EXI|SI|MTX|PSMTX|C_MTX|PSVEC|VEC|SO|IP|DC|IC|LC|THP|mem|str|sprintf|printf|sin|cos|tan|sqrt|atan|fabs|floor|ceil)'
def ft_const_table(text, spans):
    # add a top-level const to an extern pointer array read by a non-exact function
    # (`extern const char* T[]` -> `extern const char* const T[]`: HostSystem GodName, where it
    # reorders the address loads); every declaration of that name in the file changes together
    out = []
    used = set()
    for a, e in spans:
        used |= set(re.findall(r'\b(%s)\b' % ID, text[a:e]))
    pat = re.compile(r'^(extern\s+(?:const\s+)?%s\s*\*)\s*(%s)\s*(\[[^\]]*\]\s*;)' % (ID, ID), re.M)
    names = {}
    for m in pat.finditer(text):
        names.setdefault(m.group(2), []).append(m)
    # names reached through a #define alias count too
    used |= {v for k, v in re.findall(r'^#define\s+(%s)\s+(%s)\s*$' % (ID, ID), text, re.M) if k in used}
    for nm in sorted(names):
        if nm not in used:
            continue
        out.append(re.sub(r'^(extern\s+(?:const\s+)?%s\s*\*)\s*(%s)\s*(\[[^\]]*\]\s*;)' % (ID, re.escape(nm)),
                          lambda m: m.group(1) + ' const ' + m.group(2) + m.group(3), text, flags=re.M))
    return out


FILE_TRICKS = [('decl_widen', ft_decl_widen), ('ret_type', ft_ret_type), ('pragma', ft_pragma), ('pragma_alt', ft_pragma_alt), ('const_table', ft_const_table)]
# tricks that change a declaration's meaning: accepted only when they make a function exact,
# even with --keep-gains
EXACT_ONLY = {'decl_widen', 'ret_type', 'widen_local', 'pragma', 'pragma_alt', 'hoist_const'}


def t_ternary_if(b):
    # return c ? a : b;  ->  if (c) { return a; } return b;
    def r(m):
        ind = m.group(1).split('\n')[-1]
        lead = m.group(1)[:len(m.group(1)) - len(ind)]
        return '%s%sif (%s) {\n%s    return %s;\n%s}\n%sreturn %s;' % (
            lead, ind, m.group(2), ind, m.group(3), ind, ind, m.group(4))
    return sub_each(b, r'^([ \t]*)return ([^;?\n]+?) \? ([^;:\n]+?) : ([^;\n]+);', r, re.M)


def _switch_blocks(lines, i):
    """For a `switch (...) {` at lines[i], return (label_indent, [(start, end)], close) or None:
    each block is its case/default labels plus body, up to the next label at the same indent."""
    ind = len(lines[i]) - len(lines[i].lstrip())
    j = i + 1
    blocks = []
    lab = None
    while j < len(lines):
        l = lines[j]
        s = l.strip()
        li = len(l) - len(l.lstrip())
        if s.startswith('}') and li == ind:
            if lab is not None:
                blocks.append((lab, j))
            return blocks, j
        if li in (ind, ind + 4) and re.match(r'(case\b.*|default\s*):\s*$', s):
            if lab is not None and not re.match(r'(case\b.*|default\s*):\s*$', lines[j - 1].strip()):
                blocks.append((lab, j))
                lab = j
            elif lab is None:
                lab = j
        elif lab is None and s:
            return None
        j += 1
    return None


def t_case_order(b):
    # move one case block of a switch to another position; only when no block falls through
    # (each ends in break/return/continue/an endless loop, or is last and gets a break)
    lines = b.split('\n')
    out = []
    for i, l in enumerate(lines):
        if not re.match(r'\s*switch\s*\(.*\)\s*\{\s*$', l):
            continue
        r = _switch_blocks(lines, i)
        if not r or len(r[0]) < 2:
            continue
        blocks, close = r
        ind = ' ' * (len(lines[blocks[0][0]]) - len(lines[blocks[0][0]].lstrip()) + 4)
        bodies = []
        ok = True
        for k, (a, e) in enumerate(blocks):
            body = lines[a:e]
            last = next((x.strip() for x in reversed(body) if x.strip()), '')
            if not re.match(r'(break|continue|return\b[^;]*|goto \w+);$|\}$', last):
                if k == len(blocks) - 1:
                    body = body + [ind + 'break;']
                else:
                    ok = False
                    break
            if last == '}' and not any(re.match(r'\s*(while \(true\)|for \(;;\))', x) for x in body):
                ok = False  # a block ending in a brace: can't tell whether it falls through
                break
            bodies.append(body)
        if not ok:
            continue
        n = len(bodies)
        for src in range(n):
            for dst in range(n):
                if src == dst or dst == src + 1 and False:
                    continue
                order = list(range(n))
                order.insert(dst, order.pop(src))
                if order == list(range(n)):
                    continue
                new = lines[:blocks[0][0]] + [x for k in order for x in bodies[k]] + lines[close:]
                out.append('\n'.join(new))
        if len(out) > 40:
            break
    return out


def t_decl_assign(b):
    # `T a = e1; T b = e2;` (adjacent, independent, no calls) -> `T a; T b; a = e1; b = e2;`
    # with the assignments in either order (FindPlace CanPlace's load order)
    out = []
    lines = b.split('\n')
    dec = re.compile(r'^(\s+)((?:const )?%s[\s*]+)(%s) = ([^;]*);\s*$' % (ID, ID))
    for i in range(1, len(lines) - 1):
        m1, m2 = dec.match(lines[i]), dec.match(lines[i + 1])
        if not (m1 and m2) or m1.group(1) != m2.group(1):
            continue
        if any(re.search(r'\w\s*\(', m.group(4)) for m in (m1, m2)):
            continue
        if re.search(r'\b%s\b' % m1.group(3), m2.group(4)) or re.search(r'\b%s\b' % m2.group(3), m1.group(4)):
            continue
        ind = m1.group(1)
        ty1, ty2 = m1.group(2).replace('const ', ''), m2.group(2).replace('const ', '')
        decls = [ind + ty1 + m1.group(3) + ';', ind + ty2 + m2.group(3) + ';']
        a1 = ind + '%s = %s;' % (m1.group(3), m1.group(4))
        a2 = ind + '%s = %s;' % (m2.group(3), m2.group(4))
        for asg in ([a1, a2], [a2, a1]):
            out.append('\n'.join(lines[:i] + decls + asg + lines[i + 2:]))
            out.append('\n'.join(lines[:i] + decls[::-1] + asg + lines[i + 2:]))
    return out


def t_hoist_const(b):
    # read p->m into a local at the top of the body, for a `const T* p` parameter whose member
    # is read at least twice and never written (Geometry SideProduct); one hoist, then all of
    # them in first-use order, then in reverse order
    m = re.match(r'([^{]*\()([^)]*)\)[^{]*\{\n', b)
    if not m:
        return []
    params = re.findall(r'(?:const )?(%s)\s*\*\s*(%s)' % (ID, ID), m.group(2))
    head, body = b[:m.end()], b[m.end():]
    ind = re.match(r'[ \t]*', body).group(0) or '    '
    reads = []
    for ty, p in params:
        for mm in re.finditer(r'\b%s->(%s)\b(?!\s*\()' % (re.escape(p), ID), body):
            key = (p, mm.group(1))
            if key not in [k for k, _ in reads]:
                reads.append((key, mm.start()))
    cands = []
    for (p, f), pos in reads:
        use = r'\b%s->%s\b' % (re.escape(p), f)
        if len(re.findall(use, body)) < 2 or re.search(use + r'\s*([-+*/|&^]?=(?!=)|\+\+|--)', body):
            continue
        cands.append((p, f))
    def hoist(keys):
        nb = body
        decl = ''
        for p, f in keys:
            nm = p + f[0].upper() + f[1:] if not f.startswith('m') else p + f[1:]
            nm = re.sub(r'\W', '', nm)
            if re.search(r'\b%s\b' % nm, b):
                return None
            nb = re.sub(r'\b%s->%s\b' % (re.escape(p), f), nm, nb)
            decl += '%s__typeof__(%s->%s) %s = %s->%s;\n' % (ind, p, f, nm, p, f)
        return head + decl + nb
    out = []
    for k in cands:
        out.append(hoist([k]))
    if len(cands) > 1:
        out.append(hoist(cands))
        out.append(hoist(cands[::-1]))
    return [o for o in out if o]


def t_merge_temp(b):
    # `T d = E; ...uses of d...; x = d + Y;` -> `x = E; ...x...; x += Y;` when d is dead after and
    # x is unused in between (Geometry RandomPointInTriangle: the result reuses the temp's register)
    out = []
    lines = b.split('\n')
    for i, ln in enumerate(lines):
        m = re.match(r'(\s*)(?:const )?(?:f32|f64|int|s32|u32|s16|u16|u8|s8)\s+(%s)\s*=\s*(.+);\s*$' % ID, ln)
        if not m:
            continue
        ind, d, e = m.groups()
        for j in range(i + 1, min(i + 12, len(lines))):
            mm = re.match(r'(\s*)(%s)\s*=\s*(?:%s\s*([-+*])\s*(.+)|(.+?)\s*([+*])\s*%s)\s*;\s*$' % (ID, re.escape(d), re.escape(d)), lines[j])
            if not mm or mm.group(1) != ind:
                continue
            x = mm.group(2)
            op = mm.group(3) or mm.group(6)
            y = mm.group(4) or mm.group(5)
            if x == d or re.search(r'\b%s\b' % re.escape(d), y):
                break
            mid = lines[i + 1:j]
            if any(re.search(r'\b%s\b' % re.escape(x), s) for s in mid):
                break
            rest = '\n'.join(lines[j + 1:])
            # d must be dead after: no use until the end of its block
            depth = 0
            dead = True
            for s in lines[j + 1:]:
                depth += s.count('{') - s.count('}')
                if depth < 0:
                    break
                if re.search(r'\b%s\b' % re.escape(d), s):
                    dead = False
                    break
            if not dead:
                break
            nl_ = lines[:i] + ['%s%s = %s;' % (ind, x, e)]
            nl_ += [re.sub(r'\b%s\b' % re.escape(d), x, s) for s in mid]
            nl_ += ['%s%s %s= %s;' % (ind, x, op, y)] + lines[j + 1:]
            out.append('\n'.join(nl_))
            break
    return out


def t_split_index(b):
    # p = &arr[i];  <->  p = arr; p += i;   (MWCC computes the address in another order)
    v = sub_each(b, r'^([ \t]+)((?:%s[ *]+)?)(%s) = &([\w.>-]+)\[([^\[\]\n]+)\];' % (ID, ID),
                 lambda m: None if re.search(r'\b%s\b' % m.group(3), m.group(4) + ' ' + m.group(5)) else
                 '%s%s%s = %s;\n%s%s += %s;' % (m.group(1), m.group(2), m.group(3), m.group(4), m.group(1), m.group(3), m.group(5)), re.M)
    v += sub_each(b, r'^([ \t]+)(%s) = ([\w.>-]+);\n[ \t]+\2 \+= ([^;\n]+);' % ID,
                  lambda m: None if re.search(r'\b%s\b' % m.group(2), m.group(3) + ' ' + m.group(4)) else
                  '%s%s = &%s[%s];' % m.groups(), re.M)
    return v


def t_incr_order(b):
    # for (...; i++, p++)  ->  for (...; p++, i++)   only when neither step uses the other's variable
    step = r'(%s)(\+\+|--| [-+]= [\w.]+)' % ID

    def swap(m):
        x, sx, y, sy = m.groups()
        if x == y or re.search(r'\b%s\b' % x, sy) or re.search(r'\b%s\b' % y, sx):
            return None
        return '; %s%s, %s%s)' % (y, sy, x, sx)
    return sub_each(b, r'; %s, %s\)(?= \{|$)' % (step, step), swap, re.M)


def t_minus_one(b):
    # x == -1  <->  x == 0xFFFFFFFF   (addis/cmplwi instead of cmpwi; the same test up to 32 bits)
    v = sub_each(b, r'([!=]=) -1\b(?!\.)', r'\1 0xFFFFFFFF')
    v += sub_each(b, r'([!=]=) 0x[Ff]{8}\b', r'\1 -1')
    return v


TRICKS = [('ret_ternary', t_ret_ternary), ('not_eq0', t_not_eq0), ('half', t_half), ('swap_cmp', t_swap_cmp),
          ('compound', t_compound), ('widen_local', t_widen_local), ('const_local', t_const_local),
          ('for_decl', t_for_decl), ('swap_decl', t_swap_decl), ('split_and', t_split_and), ('name_arg', t_name_arg),
          ('wrap_call', t_wrap_call), ('wrap_ccall', t_wrap_ccall), ('ternary_if', t_ternary_if),
          ('wrap_member_rd', t_wrap_member_rd), ('wrap_member_id', t_wrap_member_id), ('wrap_arg', t_wrap_arg), ('name_member', t_name_member), ('swap_stmt', t_swap_stmt), ('case_order', t_case_order), ('decl_assign', t_decl_assign), ('hoist_const', t_hoist_const), ('merge_temp', t_merge_temp),
          ('split_index', t_split_index), ('incr_order', t_incr_order), ('minus_one', t_minus_one)]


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
    for tn, fn in FILE_TRICKS:
        if only and tn not in only:
            continue
        try:
            vs = fn(src.text, list(spans))
        except Exception as ex:
            print('  trick %s failed: %s' % (tn, ex))
            continue
        for t in vs:
            if t not in seen:
                seen.add(t)
                out.append((tn, '(file)', t))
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
        # screen in one module when every module's copy has the same non-exact scores (the
        # shared-source case); rescore only the variants that gain there in all modules
        names = src.names()
        sig = {u: sorted(round(p, 3) for p in fs.values() if p < 100) for u, fs in base.items()}
        screen = len(names) > 1 and len({tuple(s) for s in sig.values()}) == 1
        with ThreadPoolExecutor(jobs) as ex:
            if screen:
                b0 = {names[0]: base[names[0]]}
                pre = list(ex.map(lambda v: src.score(v[2], only=[0]), vs))
                keep = [r is not None and (lambda g: g[0] and not g[1])(pscore.compare(b0, r)) for r in pre]
                res = list(ex.map(lambda kv: src.score(kv[1][2]) if keep[kv[0]] else None, enumerate(vs)))
            else:
                res = list(ex.map(lambda v: src.score(v[2]), vs))
        best = None
        for (tn, nm, t), r in zip(vs, res):
            if r is None:
                continue
            gains, losses, exact = pscore.compare(base, r)
            if losses or not gains:
                continue
            if not exact and (not keep_gains or tn in EXACT_ONLY):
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
