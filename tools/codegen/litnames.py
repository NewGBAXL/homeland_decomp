# litnames.py <unit>...: after inline_strings.py, rename the units' symbols.txt string entries
# to the compiler's @N literal names, so objdiff pairs them again (it pairs data by name; the
# bytes already match). Only unreferenced lbl_ entries at the address of one of our @N symbols
# are renamed. Units are objdiff names (alone/alone/unk_00C5B4). Build first; rebuild after.
import json, re, subprocess, glob, sys
units = sys.argv[1:]
od = json.load(open('objdiff.json'))
srcwords = set()
for f in glob.glob('src/**/*.*', recursive=True) + glob.glob('include/**/*.*', recursive=True):
    try: srcwords.update(re.findall(r'\w+', open(f, encoding='latin-1').read()))
    except IsADirectoryError: pass
def syms(path):
    out = subprocess.run(['build/binutils/powerpc-eabi-objdump', '-t', path], capture_output=True, text=True).stdout
    r = {}
    for l in out.splitlines():
        m = re.match(r'^([0-9a-f]{8}) (.{7}) (\.\w+)\s+([0-9a-f]{8}) (\S+)$', l)
        if m and m.group(3) in ('.data', '.rodata'):
            r[(m.group(3), int(m.group(1), 16))] = (m.group(5), int(m.group(4), 16))
    return r
for name in units:
    u = next(x for x in od['units'] if x['name'] == name)
    mod = name.split('/')[0]
    cdir = 'config/GHEE91' if mod == 'main' else 'config/GHEE91/' + mod
    unit = re.sub(r'^build/GHEE91/(?:\w+/)?obj/', '', u['target_path'])[:-2]
    # split start addresses
    sp, cur = {}, None
    for l in open(cdir + '/splits.txt'):
        m = re.match(r'^(\S+):\s*$', l)
        if m: cur = m.group(1).rsplit('.', 1)[0]; continue
        m = re.match(r'\s+(\.\w+)\s+start:(0x\w+)', l)
        if m and cur == unit: sp[m.group(1)] = int(m.group(2), 16)
    ours, tgt = syms(u['base_path']), syms(u['target_path'])
    ren = {}
    for (sec, v), (n, s) in ours.items():
        if n.startswith('@') and (sec, v) in tgt:
            old = tgt[(sec, v)][0]
            if old.startswith('lbl_') and old not in srcwords:
                ren[old] = (n, s, sec, sp[sec] + v)
    lines = open(cdir + '/symbols.txt', newline='').read().split('\n')
    k = 0
    for i, l in enumerate(lines):
        m = re.match(r'^(\S+) = (\.\w+):(0x[0-9A-F]+); // (.*?)(\r?)$', l)
        if m and m.group(1) in ren:
            n, s, sec, addr = ren[m.group(1)]
            assert m.group(2) == sec and int(m.group(3), 16) == addr, l
            attrs = re.sub(r'\s*(size:0x[0-9A-Fa-f]+|scope:\w+)', '', m.group(4)).split()
            attrs[1:1] = ['size:0x%X' % s, 'scope:local']
            lines[i] = '%s = %s:%s; // %s%s' % (n, sec, m.group(3), ' '.join(attrs), m.group(5)); k += 1
    open(cdir + '/symbols.txt', 'w', newline='').write('\n'.join(lines))
    print(name, k, 'renamed of', len(ren))
