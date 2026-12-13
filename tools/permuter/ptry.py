#!/usr/bin/env python3
# ptry.py <source> <old> <new> [<old2> <new2> ...] [--apply]
#
# Scores one source edit (each old text must occur exactly once; pairs are applied in
# order) in every module sharing the source, with pscore (the tree is untouched unless
# --apply), and prints each function whose score changed, plus the remaining non-exact ones.
# '\n' in old/new is a newline. Several edits can be tried at once with '|||' separating
# alternatives in <new> (only for a single old/new pair): each alternative is scored.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore


def main():
    args = [a for a in sys.argv[1:] if a != '--apply']
    apply = '--apply' in sys.argv
    path, pairs = args[0], args[1:]
    if len(pairs) % 2:
        sys.exit('old/new must come in pairs')
    src = pscore.Source(path)
    base = src.score(src.text)
    if base is None:
        sys.exit('base does not compile')
    if len(pairs) == 2 and '|||' in pairs[1]:
        alts = [[pairs[0], n] for n in pairs[1].split('|||')]
    else:
        alts = [pairs]
    for alt in alts:
        t = src.text
        ok = True
        for i in range(0, len(alt), 2):
            old, new = alt[i].replace('\\n', '\n'), alt[i + 1].replace('\\n', '\n')
            if t.count(old) != 1:
                print('old text occurs %d times: %r' % (t.count(old), old[:60]))
                ok = False
                break
            t = t.replace(old, new)
        if not ok:
            continue
        r = src.score(t)
        print('== %s' % (alt[-1].replace('\n', '\\n')[:100]))
        if r is None:
            print('   does not compile')
            continue
        gains, losses, exact = pscore.compare(base, r)
        for u, s, p, q in gains + losses:
            print('   %-5s %-40s %7.3f -> %7.3f%s' % (u.split('/')[0], s[:40], p, q, '  EXACT' if q == 100 else ''))
        left = [(u, s, q) for u, fs in r.items() for s, q in fs.items() if q < 100]
        print('   still non-exact: %s' % (', '.join('%s %s %.2f' % (u.split('/')[0], s[:30], q) for u, s, q in left) or 'none'))
        if apply and len(alts) == 1:
            src.write(t)
            print('   applied')
    src.close()


if __name__ == '__main__':
    main()
