#!/usr/bin/env python3
"""declorder.py [-j N] [-n MAX] [--min P] [--apply] <source>[:<function>] ...

MWCC picks registers partly by the order locals are declared. This permutes the block of
uninitialised declarations a function opens with, and reports the best order if it raises that
function and lowers nothing in any module sharing the source. With no function, it does every
non-exact one at P% or more (default 95). Up to MAX orders each (default 400): all of them when
they fit, else every single move plus random orders.

--apply writes the winners, unless the file changed on disk meanwhile. Run the full gate afterwards.
In C++, reordering locals that have constructors also reorders the constructor calls: read those.

    python3 tools/permuter/declorder.py src/avetcp/udp.c:AT_UDP_Send
    python3 tools/permuter/declorder.py --min 97 --apply src/avetcp/tcpwin_3.c
"""
import argparse, itertools, math, os, random, re, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore

DECL = re.compile(r'^\s+(?!(?:return|delete|goto|throw|typedef|static|extern)\b)[A-Za-z_][\w :<>]*[ *&]+\w+(?:\[[^\]\n]*\])*;[^\n]*\n$')


def decl_block(text, start):
    """(start, end, lines) of the declarations that open the function body at start."""
    end, lines = start, []
    while True:
        e = text.find('\n', end) + 1
        if not e or not DECL.match(text[end:e]):
            return start, end, lines
        lines.append(text[end:e])
        end = e


def orders(k, limit, rng):
    if math.factorial(k) <= limit:
        return [o for o in itertools.permutations(range(k)) if o != tuple(range(k))]
    s = set()
    for x in range(k):
        for y in range(k):
            q = list(range(k))
            q.insert(y, q.pop(x))
            s.add(tuple(q))
    while len(s) < limit:
        q = list(range(k))
        rng.shuffle(q)
        s.add(tuple(q))
    s.discard(tuple(range(k)))
    return sorted(s)


def search(src, base, fn, limit, ex):
    """(before, after, lines, text, scores) of the best order for one function, or None."""
    defs = pscore.find_defs(src.text, fn)
    if len(defs) != 1:
        print('skip %s: %d definitions found' % (fn, len(defs)), flush=True)
        return None
    a, e = defs[0]
    i, j, lines = decl_block(src.text, src.text.index('{', a) + src.text[src.text.index('{', a):].index('\n') + 1)
    if len(lines) < 2:
        return None
    texts = [src.text[:i] + ''.join(lines[x] for x in o) + src.text[j:]
             for o in orders(len(lines), limit, random.Random(1))]
    best = None
    for t, r in zip(texts, ex.map(src.score, texts)):
        if r is None:
            continue
        gains, losses, _ = pscore.compare(base, r)
        mine = [(p, q) for _, s, p, q in gains if pscore.demangle(s) == fn]
        if mine and not losses:
            key = sum(q - p for p, q in mine)
            if best is None or key > best[0] + 1e-9:
                best = (key, mine[0], t, r)
    if best is None:
        return None
    t = best[2]
    return best[1][0], best[1][1], t[i:j], t, best[3]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('target', nargs='+')
    ap.add_argument('-j', type=int, default=8)
    ap.add_argument('-n', type=int, default=400)
    ap.add_argument('--min', type=float, default=95.0)
    ap.add_argument('--apply', action='store_true')
    a = ap.parse_args()
    with ThreadPoolExecutor(a.j) as ex:
        for target in a.target:
            path, _, only = target.partition(':')
            src = pscore.Source(path)
            disk = open(os.path.join(pscore.ROOT, src.path), 'rb').read()
            base = src.score(src.text)
            if not base:
                print('skip %s: does not compile, or no unit is built from it' % path)
                continue
            fns = [only] if only else sorted({pscore.demangle(s) for d in base.values()
                                              for s, p in d.items() if a.min <= p < 100} - {None})
            for fn in fns:
                w = search(src, base, fn, a.n, ex)
                if not w:
                    print('-- %s:%s no better order' % (path, fn), flush=True)
                    continue
                print('== %s:%s %.2f -> %.2f\n%s' % (path, fn, w[0], w[1], w[2]), flush=True)
                src.text, base = w[3], w[4]
                if a.apply:
                    if open(os.path.join(pscore.ROOT, src.path), 'rb').read() != disk:
                        print('not applied: %s changed on disk' % path)
                        break
                    src.write(src.text)
                    disk = open(os.path.join(pscore.ROOT, src.path), 'rb').read()
            src.close()


if __name__ == '__main__':
    main()
