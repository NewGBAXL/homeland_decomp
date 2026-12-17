#!/usr/bin/env python3
"""pvar.py [-j N] <source> <variants.py> [<source> <variants.py> ...]

Scores hand-written variants in parallel with pscore: like vrun.py, but the tree is never
touched, so it can run while ninja or another search does. Each variants file defines

    VARS = [(name, old, new), ...]   text edits. old and new may both be lists: all pairs are applied
                                     in order. Each old must occur exactly once; text uses \\n line ends.
    FN   = 'AT_UDP_Send'             optional: show only symbols containing this, plus anything that drops

Prints one line per variant with the scores that changed, in every module sharing the source.
"""
import os, runpy, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore


def one(src, base, fn, var):
    name, old, new = var
    pairs = [(old, new)] if isinstance(old, str) else list(zip(old, new))
    t = src.text
    for o, n in pairs:
        if t.count(o) != 1:
            return '!! %s: old text found %d times: %r' % (name, t.count(o), o[:60])
        t = t.replace(o, n)
    r = src.score(t)
    if r is None:
        return '!! %s: does not compile' % name
    gains, losses, _ = pscore.compare(base, r)
    ch = ['%s %s %.2f->%.2f' % (u.split('/')[0], s[:40], p, q) for u, s, p, q in gains if fn in s]
    ch += ['%s %s %.2f->%.2f' % (u.split('/')[0], s[:40], p, q) for u, s, p, q in losses]
    return '== %s | %s' % (name, '; '.join(ch) or 'no change')


def main():
    a = sys.argv[1:]
    jobs = 8
    if a[:1] == ['-j']:
        jobs, a = int(a[1]), a[2:]
    if not a or len(a) % 2 or a[0].startswith('-'):
        sys.exit(__doc__)
    with ThreadPoolExecutor(jobs) as ex:
        work = []
        for path, vf in zip(a[::2], a[1::2]):
            spec = runpy.run_path(vf)
            src = pscore.Source(path)
            base = src.score(src.text)
            if not base:
                sys.exit('%s: does not compile, or no unit is built from it' % path)
            work.append((src, [ex.submit(one, src, base, spec.get('FN', ''), v) for v in spec['VARS']]))
        for src, fs in work:
            print('###', src.path)
            for f in fs:
                print(f.result(), flush=True)
            src.close()


if __name__ == '__main__':
    main()
