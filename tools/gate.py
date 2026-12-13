#!/usr/bin/env python3
"""The landing gate: rebuild, verify every binary, and check that no function got worse.

    python3 tools/gate.py                  # rebuild + sha1 + drop check against the baseline
    python3 tools/gate.py --no-build       # only compare build/GHEE91/report.json with the baseline
    python3 tools/gate.py --save-baseline  # after landing: the current report becomes the baseline

Steps:
  1. delete the linked outputs (main.dol, every .rel) so a failed link can't leave old,
     still-matching binaries behind, then run ninja and require it to succeed;
  2. `sha1sum -c config/GHEE91/build.sha1` must report every file OK;
  3. every function in the baseline report must score at least as well now (by unit and
     address). Newly exact functions are listed.

The baseline is build/scratch/rb.json (git-ignored, per checkout). Without one, step 3 is
skipped with a warning: save one from a known-good build with --save-baseline.
Exit status 0 only if every step passed.
"""
import json, os, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSION = 'GHEE91'
REPORT = os.path.join(ROOT, 'build', VERSION, 'report.json')
BASELINE = os.path.join(ROOT, 'build', 'scratch', 'rb.json')
SHA1 = os.path.join(ROOT, 'config', VERSION, 'build.sha1')
TOL = 0.05


def load(path):
    r = json.load(open(path))
    d = {}
    for u in r['units']:
        for f in u.get('functions', []):
            a = f.get('metadata', {}).get('virtual_address')
            d[(u['name'], a)] = (f['name'], f.get('fuzzy_match_percent') or 0)
    return d, r.get('measures', {})


def compare(base_path, cur_path):
    a, ma = load(base_path)
    b, mb = load(cur_path)
    up = down = exact = 0
    for k, (n, s) in a.items():
        if k not in b:
            continue
        n2, s2 = b[k]
        if s2 < s - TOL:
            print('DROP  %s %s %.2f -> %s %.2f' % (k[0], n, s, n2, s2))
            down += 1
        elif s2 > s + TOL:
            up += 1
            if s2 >= 100:
                exact += 1
                print('EXACT %s %s %.2f -> 100' % (k[0], n2, s))
    print('functions: %d up, %d down, %d newly exact' % (up, down, exact))
    for k in ('matched_code_percent', 'matched_data_percent', 'matched_functions', 'complete_units'):
        if k in ma or k in mb:
            print('  %-22s %s -> %s' % (k, ma.get(k), mb.get(k)))
    return down == 0


def build():
    out = os.path.join(ROOT, 'build', VERSION)
    for name in os.listdir(out) if os.path.isdir(out) else []:
        p = os.path.join(out, name)
        if name == 'main.dol':
            os.remove(p)
        elif os.path.isdir(p):
            rel = os.path.join(p, name + '.rel')
            if os.path.exists(rel):
                os.remove(rel)
    r = subprocess.run(['ninja'], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        lines = [l for l in (r.stdout + r.stderr).splitlines() if 'FORCEACTIVE' not in l and 'Ignored.' not in l]
        print('\n'.join(lines[-30:]))
        print('GATE: ninja failed')
        return False
    return True


def sha1():
    r = subprocess.run(['sha1sum', '-c', SHA1], cwd=ROOT, capture_output=True, text=True)
    print(r.stdout.strip())
    lines = [l for l in r.stdout.splitlines() if l.strip()]
    ok = sum(1 for l in lines if l.endswith(': OK'))
    print('sha1: %d/%d OK' % (ok, len(lines)))
    return r.returncode == 0 and ok == len(lines) and ok > 0


def main():
    args = sys.argv[1:]
    if '--save-baseline' in args:
        os.makedirs(os.path.dirname(BASELINE), exist_ok=True)
        shutil.copy(REPORT, BASELINE)
        print('baseline saved: %s' % BASELINE)
        return 0
    ok = True
    if '--no-build' not in args:
        ok = build() and sha1()
        if not ok:
            print('GATE: FAILED')
            return 1
    if os.path.exists(BASELINE):
        ok = compare(BASELINE, REPORT) and ok
    else:
        print('warning: no baseline (%s); drop check skipped. Save one with --save-baseline.' % BASELINE)
    print('GATE: %s' % ('PASSED' if ok else 'FAILED'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
