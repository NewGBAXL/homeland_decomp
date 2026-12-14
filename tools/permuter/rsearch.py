#!/usr/bin/env python3
"""rsearch.py [-j N] [--iters N] [--min P] [--max P] [--classes c1,c2] [--limit K] [--seed S] [--src REGEX]

A permuter on the real source: random hill-climbing with the tricks.py library, no harness.

Targets come from build/scratch/census.json (run census.py first), filtered by class (default
the register/order-only ones: reg-gpr,reg-fpr,mixed,sched,slot) and match percentage. For each
target function, in a pool of N worker processes:
  - apply one random trick at a random site of the current body, score the target in one module
    with pscore (the tree is not touched);
  - accept the variant if the target scores at least as well (equal scores with probability 1/2,
    so the search can drift across plateaus), so tricks stack the way decomp-permuter's random
    edits do;
  - when the target reaches 100%, score every module sharing the source and keep the result only
    if no function anywhere gets worse.
Winners are written as diffs to build/scratch/rsearch/ (nothing is applied); review and minimise
them before landing (tricks such as name_arg use __typeof__ and identity-inline wrappers).
"""
import difflib, json, multiprocessing, os, random, re, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pscore
import tricks

OUT = os.path.join(pscore.ROOT, 'build/scratch/rsearch')


def find_body(text, nm):
    defs = pscore.find_defs(text, nm)
    return defs[0] if len(defs) == 1 else None


def target_score(r, unit, sym):
    if r is None or unit not in r:
        return None
    return r[unit].get(sym)


def search(job):
    path, nm, iters, seed = job
    rnd = random.Random(seed)
    t0 = time.time()
    try:
        src = pscore.Source(path)
    except Exception as ex:
        return {'source': path, 'function': nm, 'error': 'source: %s' % ex}
    try:
        base = src.score(src.text)
        if base is None:
            return {'source': path, 'function': nm, 'error': 'base does not compile'}
        names = src.names()
        # the target's symbol per module (module-specific fn_N_ names demangle to themselves)
        mi, unit, sym = None, None, None
        for i, u in enumerate(names):
            for s, p in base.get(u, {}).items():
                if p < 100 and (pscore.demangle(s) == nm or s == nm):
                    mi, unit, sym = i, u, s
                    break
            if unit:
                break
        if unit is None:
            return {'source': path, 'function': nm, 'error': 'no non-exact symbol'}
        start = base[unit][sym]
        cur_text = src.text
        cur = start
        best = start
        accepted = 0
        partial_saved = False
        tried = 0
        body_tricks = [t for t in tricks.TRICKS]
        for it in range(iters):
            span = find_body(cur_text, nm)
            if span is None:
                break
            a, e = span
            body = cur_text[a:e]
            tn, fn = rnd.choice(body_tricks)
            try:
                vs = fn(body)
            except Exception:
                continue
            if not vs:
                continue
            v = rnd.choice(vs)
            for pre in tricks.WRAPS.values():  # a wrapper template already in the file
                if v.startswith(pre) and pre in cur_text:
                    v = v[len(pre):]
            t = cur_text[:a] + v + cur_text[e:]
            tried += 1
            r = src.score(t, only=[mi])
            s = target_score(r, unit, sym)
            if s is None:
                continue
            if s > cur + 1e-9 or (abs(s - cur) < 1e-9 and rnd.random() < 0.5):
                cur_text, cur = t, s
                accepted += 1
                best = max(best, s)
            if s >= 100:
                full = src.score(t)
                if full is None:
                    continue
                gains, losses, exact = pscore.compare(base, full)
                if losses or not any(s_ == sym for _, s_, _, _ in exact):
                    if not partial_saved:  # keep the first one for a look: what it costs elsewhere
                        partial_saved = True
                        os.makedirs(OUT, exist_ok=True)
                        stem = re.sub(r'\W', '_', '%s_%s' % (os.path.basename(path), nm))[:80]
                        open(os.path.join(OUT, stem + '.partial.diff'), 'w').write(''.join(difflib.unified_diff(
                            src.text.splitlines(True), t.splitlines(True), path, path, n=2)))
                        json.dump({'source': path, 'function': nm, 'symbol': sym,
                                   'exact': [(u, s_) for u, s_, _, _ in exact],
                                   'losses': [(u, s_, p, q) for u, s_, p, q in losses]},
                                  open(os.path.join(OUT, stem + '.partial.json'), 'w'), indent=1)
                    cur_text, cur = src.text, start  # restart from the original
                    continue
                diff = ''.join(difflib.unified_diff(src.text.splitlines(True), t.splitlines(True),
                                                    path, path, n=2))
                res = {'source': path, 'function': nm, 'symbol': sym, 'start': start, 'win': True,
                       'iters': it + 1, 'secs': round(time.time() - t0),
                       'exact': [(u, s_) for u, s_, _, _ in exact],
                       'gains': [(u, s_, p, q) for u, s_, p, q in gains]}
                os.makedirs(OUT, exist_ok=True)
                stem = re.sub(r'\W', '_', '%s_%s' % (os.path.basename(path), nm))[:80]
                open(os.path.join(OUT, stem + '.diff'), 'w').write(diff)
                json.dump(res, open(os.path.join(OUT, stem + '.json'), 'w'), indent=1)
                return res
        return {'source': path, 'function': nm, 'symbol': sym, 'start': start, 'best': best, 'win': False,
                'iters': iters, 'tried': tried, 'accepted': accepted, 'secs': round(time.time() - t0)}
    finally:
        src.close()


def main():
    argv = sys.argv[1:]
    def opt(name, default):
        return argv[argv.index(name) + 1] if name in argv else default
    jobs = int(opt('-j', max(1, (os.cpu_count() or 4) - 1)))
    iters = int(opt('--iters', 300))
    lo, hi = float(opt('--min', 97)), float(opt('--max', 99.9999))
    classes = set(opt('--classes', 'reg-gpr,reg-fpr,mixed,sched,slot').split(','))
    limit = int(opt('--limit', 0))
    seed = int(opt('--seed', 1))
    srcpat = opt('--src', '')
    rows = json.load(open(os.path.join(pscore.ROOT, 'build/scratch/census.json')))
    rep = pscore.report()
    jobs_l, seen = [], set()
    for r in sorted(rows, key=lambda r: -r['bytes']):
        if r['cls'] not in classes or not (lo <= r['pct'] <= hi) or (srcpat and not re.search(srcpat, r['src'])):
            continue
        nm = pscore.demangle(r['fn']) or r['fn']
        key = (r['src'], nm)
        if key in seen or not r['src'].endswith(('.cpp', '.c')):
            continue
        seen.add(key)
        jobs_l.append((r['src'], nm, iters, seed + len(jobs_l)))
    if limit:
        jobs_l = jobs_l[:limit]
    print('targets %d, %d workers, %d iterations each' % (len(jobs_l), jobs, iters), flush=True)
    t0 = time.time()
    results = []
    with multiprocessing.Pool(jobs) as pool:
        for res in pool.imap_unordered(search, jobs_l):
            results.append(res)
            if res.get('win'):
                print('WIN  %s %s %.2f -> 100 (%d iters, %ds) exact: %s' % (
                    res['source'], res['function'], res['start'], res['iters'], res['secs'],
                    ', '.join(u.split('/')[0] for u, _ in res['exact'])), flush=True)
            elif 'error' in res:
                print('ERR  %s %s: %s' % (res['source'], res['function'], res['error']), flush=True)
            else:
                print('---  %s %s %.2f best %.2f (%d tried, %d accepted, %ds)' % (
                    res['source'], res['function'], res['start'], res['best'], res['tried'], res['accepted'],
                    res['secs']), flush=True)
    os.makedirs(OUT, exist_ok=True)
    json.dump(results, open(os.path.join(OUT, 'last.json'), 'w'), indent=1)
    print('done: %d wins of %d in %.0fs; diffs in %s' % (
        sum(1 for r in results if r.get('win')), len(results), time.time() - t0, os.path.relpath(OUT, pscore.ROOT)))


if __name__ == '__main__':
    main()
