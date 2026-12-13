#!/usr/bin/env python3
# pragma_audit.py [paths...] [--json out.json]
#
# For every `#pragma push` block in the given sources (default: all of src/) that
# sets optimizer pragmas (optimization_level, opt_*, scheduling, peephole), scores
# the file with those pragma lines removed (pscore; the tree is untouched) and
# classifies the block:
#   unneeded  no function score changes without it
#   needed    some function gets worse without it, none better
#   harmful   some function gets better without it, none worse
#   mixed     both
# Blocks in .inc files are not scored (pscore compiles only the including .cpp).
import glob, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore

OPT = re.compile(r'^\s*#pragma\s+(optimization_level|opt_\w+|scheduling|peephole|optimizewithasm)\b')


def blocks(lines):
    """Yield (push_line_idx, [opt pragma line idxs]) for each push block."""
    for i, l in enumerate(lines):
        if re.match(r'^\s*#pragma\s+push\b', l):
            opts = []
            j = i + 1
            while j < len(lines) and (lines[j].strip().startswith('#pragma') or not lines[j].strip()):
                if OPT.match(lines[j]):
                    opts.append(j)
                j += 1
            if opts:
                yield i, opts


def main():
    args = sys.argv[1:]
    out = None
    if '--json' in args:
        k = args.index('--json'); out = args[k + 1]; del args[k:k + 2]
    paths = args or sorted(glob.glob('src/**/*.c*', recursive=True))
    results = []
    for path in paths:
        try:
            text = open(path, encoding='utf-8', errors='replace').read()
        except OSError:
            continue
        lines = text.split('\n')
        bl = list(blocks(lines))
        if not bl:
            continue
        try:
            src = pscore.Source(path)
        except Exception as e:
            print('%s: cannot score (%s)' % (path, e)); continue
        base = src.score(src.text)
        if base is None:
            print('%s: base does not compile' % path); src.close(); continue
        slines = src.text.split('\n')
        for push, opts in bl:
            t = '\n'.join(l for k, l in enumerate(slines) if k not in opts)
            r = src.score(t)
            prag = '; '.join(slines[k].strip()[8:] for k in opts)
            # the function the block wraps: first identifier followed by '(' after the pragmas
            fn = ''
            for l in slines[opts[-1] + 1:opts[-1] + 6]:
                m = re.search(r'([\w:~]+)\s*\(', l)
                if m and not l.strip().startswith('#'):
                    fn = m.group(1); break
            if r is None:
                kind, ch = 'nocompile', []
            else:
                gains, losses, _ = pscore.compare(base, r)
                ch = [(u.split('/')[0], s, p, q) for u, s, p, q in gains + losses]
                kind = ('mixed' if gains and losses else 'harmful' if gains else
                        'needed' if losses else 'unneeded')
            results.append(dict(path=path, line=push + 1, fn=fn, pragmas=prag, kind=kind,
                                changes=ch))
            print('%-9s %s:%d %s [%s] %s' % (kind, path, push + 1, fn, prag,
                  ', '.join('%s %s %.1f->%.1f' % (m, s[:28], p, q) for m, s, p, q in ch[:4])),
                  flush=True)
        src.close()
    if out:
        json.dump(results, open(out, 'w'), indent=1)
    from collections import Counter
    print('summary:', dict(Counter(r['kind'] for r in results)))


if __name__ == '__main__':
    main()
