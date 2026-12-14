#!/usr/bin/env python3
"""rmin.py <winner.json> [...]

Minimises an rsearch.py winner: undoes every edit the match does not need. The winner's diff
(the .diff beside the .json) is applied to the current source; then, keeping the result only if
every module still has the same exact functions and nothing gets worse:
  1. strips the identity wrappers (TrkId_/TrkC_/TrkRd_ calls) one occurrence at a time;
  2. folds `__typeof__(e) tmp_ = e; ... tmp_ ...` back where possible (by reverting hunks);
  3. reverts each remaining line hunk against the original, largest first, repeating to a
     fixpoint;
  4. drops wrapper templates nothing uses.
Writes <stem>.min.diff and prints it. Applies nothing to the tree.
"""
import difflib, json, os, re, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore

WRAP = re.compile(r'\b(TrkId_|TrkC_|TrkRd_)\(')


def apply_diff(text, diff):
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, 'f')
        open(p, 'w', newline='').write(text)
        r = subprocess.run(['patch', '-s', '-o', p + '.out', p], input=diff, text=True, capture_output=True)
        if r.returncode != 0:
            return None
        return open(p + '.out', newline='').read()


def strip_at(text, m):
    # remove the wrapper name and its matching parentheses: W(x) -> x
    i = m.end()
    depth = 1
    j = i
    while j < len(text) and depth:
        if text[j] == '(':
            depth += 1
        elif text[j] == ')':
            depth -= 1
        j += 1
    if depth:
        return None
    return text[:m.start()] + text[i:j - 1] + text[j:]


def main():
    for jp in sys.argv[1:]:
        res = json.load(open(jp))
        path = res['source']
        diffp = jp[:-5] + '.diff'
        src = pscore.Source(path)
        orig = src.text
        win = apply_diff(orig, open(diffp).read())
        if win is None:
            print('%s: diff does not apply to the current source' % jp)
            src.close()
            continue
        base = src.score(orig)
        want = {(u, s) for u, fs in src.score(win).items() for s, p in fs.items() if p >= 100}

        def ok(t):
            r = src.score(t)
            if r is None:
                return False
            gains, losses, exact = pscore.compare(base, r)
            have = {(u, s) for u, fs in r.items() for s, p in fs.items() if p >= 100}
            return not losses and want <= have

        cur = win
        # 1. wrappers, one occurrence at a time (restart after each success)
        changed = True
        while changed:
            changed = False
            for m in list(WRAP.finditer(cur)):
                t = strip_at(cur, m)
                if t and t != cur and ok(t):
                    cur = t
                    changed = True
                    break
        # 3. revert line hunks to a fixpoint
        changed = True
        while changed:
            changed = False
            a, b = orig.splitlines(True), cur.splitlines(True)
            ops = [o for o in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if o[0] != 'equal']
            ops.sort(key=lambda o: -((o[2] - o[1]) + (o[4] - o[3])))
            for tag, i1, i2, j1, j2 in ops:
                t = ''.join(b[:j1] + a[i1:i2] + b[j2:])
                if t != cur and ok(t):
                    cur = t
                    changed = True
                    break
        # 4. unused wrapper templates
        for w in ('TrkId_', 'TrkC_', 'TrkRd_'):
            if not re.search(r'\b%s\(' % w, cur):
                cur = re.sub(r'template <class T> static inline[^\n]*\b%s\([^\n]*\n' % w, '', cur)
        if not ok(cur):
            print('%s: minimised text no longer matches; keeping the winner' % jp)
            cur = win
        diff = ''.join(difflib.unified_diff(orig.splitlines(True), cur.splitlines(True), path, path, n=2))
        open(jp[:-5] + '.min.diff', 'w').write(diff)
        print('######## %s (%s)' % (res['function'], path))
        print(diff)
        src.close()


if __name__ == '__main__':
    main()
