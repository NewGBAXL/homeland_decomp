# swapfit.py <unit> <fn>: hill-climbs a function's leading plain declarations by
# pairwise swaps (any number of them), keeping each swap that raises the
# function's odiff score. Saved-register assignment follows declaration order,
# so this fixes register-permutation near-misses (AT_IP4_IsMyAddr, AT_DNS_TimerAddrCache).
import itertools,subprocess,re,sys
from pathlib import Path
u,fn=sys.argv[1],sys.argv[2]; nfix=int(sys.argv[3]) if len(sys.argv)>3 else -1
p=Path('src/avetcp/%s.c'%u); base=p.read_text()
m=re.search(r'\n[^\n;]*\b%s\([^;{]*\)\s*\{\n'%fn, base)
if not m: print(fn,'nodef'); sys.exit()
i=m.end()
lines=[]
k=i
while True:
    e=base.index('\n',k)
    l=base[k:e+1]
    if re.match(r'    [A-Za-z_][\w ]*\*?\s*\**\w+(\[[^\]]*\])?( = [^;()]*(\([^;()]*\))?[^;()]*)?;\n$', l) and '(' not in l.split('=')[0]:
        lines.append(l); k=e+1
    else: break
block=''.join(lines)
def sc():
    if subprocess.run(['ninja','build/GHEE91/src/avetcp/%s.o'%u],capture_output=True).returncode: return 0
    o=subprocess.run(['python3','tools/codegen/odiff.py','main/avetcp/'+u,fn],capture_output=True,text=True).stdout
    mm=re.search(r'match ([\d.]+)',o); return float(mm.group(1)) if mm else 0
b0=sc(); cur=list(lines); curs=b0
if len(cur)<2: print(fn,'skip'); sys.exit()
improved=True
while improved and curs<100:
    improved=False
    for a in range(len(cur)):
        for b in range(a+1,len(cur)):
            t=list(cur); t[a],t[b]=t[b],t[a]
            p.write_text(base[:i]+''.join(t)+base[i+len(block):]); x=sc()
            if x>curs+1e-9:
                cur,curs=t,x; improved=True; break
        if improved: break
p.write_text(base[:i]+''.join(cur)+base[i+len(block):])
print(fn,b0,'->',curs)
sc()
