#!/usr/bin/env python3
# pscore.py: compile and score source variants in parallel without touching the tree or ninja.
# (The engine of build/scratch/optsweep2.py, made a library.)
#
#   from pscore import Source
#   s = Source('src/shared/X.cpp')        # every objdiff unit built from it (wrappers included)
#   base = s.score(s.text)                # {unit: {symbol: percent}} or None on a compile error
#   var  = s.score(edited_text)
#
# Each call compiles a temp copy (same basename, extra -i <srcdir> so quoted includes resolve)
# with each unit's own ninja command and scores all functions with objdiff direct mode
# (functionRelocDiffs=none, as report.json). Thread-safe: run many score() calls in a pool.
# Text is handled with '\n' line ends; the file's own line ends are restored when compiling.
import json, os, re, shlex, subprocess, tempfile, shutil, threading

ROOT = subprocess.run(['git', 'rev-parse', '--show-toplevel'], capture_output=True, text=True).stdout.strip() or os.getcwd()
_od = None
_rep = None
_lock = threading.Lock()


def _objdiff_units():
    global _od
    if _od is None:
        _od = json.load(open(os.path.join(ROOT, 'objdiff.json')))['units']
    return _od


def report():
    """{unit: {symbol: fuzzy percent}} from build/GHEE91/report.json."""
    global _rep
    if _rep is None:
        r = json.load(open(os.path.join(ROOT, 'build/GHEE91/report.json')))
        _rep = {u['name']: {f['name']: (f.get('fuzzy_match_percent') or 0) for f in u.get('functions', [])}
                for u in r['units']}
    return _rep


def real_source(sp):
    """A pure wrapper (`#include "shared/X.cpp"` plus comments) compiles the shared source."""
    try:
        wl = [l for l in open(os.path.join(ROOT, sp), encoding='latin-1').read().split('\n')
              if l.strip() and not l.strip().startswith('//')]
        m = re.match(r'#include "(shared/[^"]+)"', wl[0].strip()) if len(wl) == 1 else None
        if m:
            return 'src/' + m.group(1)
    except (OSError, IndexError):
        pass
    return sp


def units_by_source():
    """{real source path: [objdiff unit dicts]}"""
    res = {}
    for u in _objdiff_units():
        sp = u.get('metadata', {}).get('source_path')
        if sp and u.get('target_path') and u.get('base_path'):
            res.setdefault(real_source(sp), []).append(u)
    return res


def _ccmd(u):
    r = subprocess.run(['ninja', '-t', 'commands', '-s', u['base_path']], capture_output=True, text=True, cwd=ROOT)
    return r.stdout.strip().split('\n')[-1].split(' && ')[0]


class Source:
    def __init__(self, path, units=None):
        self.path = path if path.startswith('src/') else 'src/' + path
        self.units = units if units is not None else units_by_source().get(self.path, [])
        raw = open(os.path.join(ROOT, self.path), newline='', encoding='latin-1').read()
        self.nl = '\r\n' if '\r\n' in raw else '\n'
        self.text = raw.replace(self.nl, '\n')
        self.cmds = [_ccmd(u) for u in self.units]
        self.tmp = tempfile.mkdtemp(prefix='ps_', dir=os.path.join(ROOT, 'build/scratch'))
        self._n = 0

    def names(self):
        return [u['name'] for u in self.units]

    def write(self, text):
        open(os.path.join(ROOT, self.path), 'w', newline='', encoding='latin-1').write(text.replace('\n', self.nl))
        self.text = text

    def score(self, text, debug=False, only=None):
        # only: indices of self.units to score (default all)
        with _lock:
            self._n += 1
            tag = 't%d' % self._n
        d = os.path.join(self.tmp, tag)
        os.makedirs(d)
        bn = os.path.basename(self.path)
        src = os.path.join(d, bn)
        open(src, 'w', newline='', encoding='latin-1').write(text.replace('\n', self.nl))
        res = {}
        try:
            for k, (u, c) in enumerate(zip(self.units, self.cmds)):
                if only is not None and k not in only:
                    continue
                od = os.path.join(d, u['name'].replace('/', '_'))
                os.makedirs(od)
                toks = [t for t in shlex.split(c) if t != '-MMD']
                i = toks.index('-c'); toks[i + 1] = src
                i = toks.index('-o'); toks[i + 1] = od
                i = toks.index('-c'); toks[i:i] = ['-i', os.path.dirname(self.path)]
                r = subprocess.run(toks, capture_output=True, text=True, cwd=ROOT)
                objs = [f for f in os.listdir(od) if f.endswith('.o')]
                if r.returncode or not objs:
                    if debug:
                        print(r.stdout[-1500:], r.stderr[-800:])
                    return None
                o = os.path.join(d, u['name'].replace('/', '_') + '.json')
                r = subprocess.run([os.path.join(ROOT, 'build/tools/objdiff-cli'), 'diff', '-c', 'functionRelocDiffs=none',
                                    '-1', os.path.join(ROOT, u['target_path']), '-2', os.path.join(od, objs[0]), '-o', o],
                                   capture_output=True, cwd=ROOT)
                if r.returncode:
                    return None
                dd = json.load(open(o))
                res[u['name']] = {s['name']: s.get('match_percent') or 0 for s in dd['left']['symbols']
                                  if 'instructions' in s or s.get('kind') == 'SYMBOL_FUNCTION'}
            return res
        finally:
            shutil.rmtree(d, ignore_errors=True)

    def close(self):
        shutil.rmtree(self.tmp, ignore_errors=True)


def compare(base, var):
    """(gains, losses, newly exact) between two score() results; each a list of (unit, sym, before, after)."""
    gains, losses, exact = [], [], []
    for u, fs in base.items():
        for s, p in fs.items():
            q = var.get(u, {}).get(s)
            if q is None:
                losses.append((u, s, p, 0))
            elif q > p + 1e-9:
                gains.append((u, s, p, q))
                if q >= 100 and p < 100:
                    exact.append((u, s, p, q))
            elif q < p - 1e-9:
                losses.append((u, s, p, q))
    return gains, losses, exact


# Function definitions in a source (column-0 'name(...) {' up to the next '\n}\n').
def demangle(n):
    n = n.strip('"')
    if n.startswith('@') or n.startswith('__sinit') or n.startswith('__op'):
        return None
    m = re.match(r'^__(ct|dt)__(?:Q\d)?(\d+)(\w+)', n)
    if m:
        k = int(m.group(2)); cls = m.group(3)[:k]
        return ('%s::%s' if m.group(1) == 'ct' else '%s::~%s') % (cls, cls)
    m = re.match(r'^(\w+?)__Q(\d)((?:\d+\w+)+?)F', n)
    if m:
        rest = m.group(3); parts = []
        while rest and rest[0].isdigit() and len(parts) < int(m.group(2)):
            k = re.match(r'\d+', rest).group(0); parts.append(rest[len(k):len(k) + int(k)]); rest = rest[len(k) + int(k):]
        return '%s::%s' % (parts[-1], m.group(1))
    m = re.match(r'^(\w+?)__(\d+)(\w+)F', n)
    if m:
        k = int(m.group(2)); return '%s::%s' % (m.group(3)[:k], m.group(1))
    m = re.match(r'^(\w+?)__F', n)
    if m:
        return m.group(1)
    return n if re.match(r'^[A-Za-z_]\w*$', n) and '__' not in n else None


def find_defs(text, name):
    res = []
    for m in re.finditer(r'^[^\s#/][^\n]*(?<![\w:~])%s\([^{;]*\{[ \t]*(//[^\n]*)?\n' % re.escape(name), text, re.M):
        end = text.find('\n}\n', m.end() - 1)
        if end >= 0:
            res.append((m.start(), end + 3))
    return res
