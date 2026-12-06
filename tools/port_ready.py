"""Port readiness: typed best candidates whose addressed callees are already owned by clean.
Run after translation_index.py and coverage_gap.py. Writes build/coverage/ready.csv."""
import csv,re,os,collections
ROOT=os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
best={r['address']:r for r in csv.DictReader(open('build/coverage/best.csv',encoding='utf-8'))}
q={r['address']:r['class'] for r in csv.DictReader(open('build/coverage/queue.csv',encoding='utf-8'))}
name2a={}
for r in csv.DictReader(open('build/coverage/translations.csv',encoding='utf-8')):
    if r['via']!='forward': name2a.setdefault(r['function'],r['address'])
HEX=re.compile(r'(00[4-6][0-9A-Fa-f]{5})')
def body(t,n):
    m=re.search(r'(?m)\b'+re.escape(n)+r'\s*\([^;{}]*\)\s*\{',t)
    if not m: return None
    i,d=t.index('{',m.start()),0
    for j in range(i,len(t)):
        d+={'{':1,'}':-1}.get(t[j],0)
        if d==0: return t[i:j+1]
out=[];cache={}
for a,r in best.items():
    if 0x56B000<=int(a,16)<=0x56E200: continue  # compiler SEH unwind funclets
    if q[a]=='clean' or r['quality'] not in ('native','legacy_calls') or int(r['lines'])<=4: continue
    p=os.path.join(ROOT,r['file'])
    if p not in cache: cache[p]=open(p,encoding='utf-8',errors='replace').read()
    b=body(cache[p],r['function'])
    if not b: continue
    callees=set(re.findall(r'\b([A-Za-z_]\w*)\s*\(',b))
    ca=set()
    for c in callees:
        m=HEX.search(c)
        if m: ca.add('0x%08X'%int(m.group(1),16))
        elif c in name2a: ca.add(name2a[c])
    ca.discard(a)
    missing=[x for x in ca if q.get(x)!='clean']
    out.append((len(missing),a,r['quality'],r['lines'],len(ca),r['function'],r['file'],' '.join(sorted(missing))))
out.sort()
with open('build/coverage/ready.csv','w',newline='',encoding='utf-8') as fh:
    w=csv.writer(fh);w.writerow(['missing_callees','address','quality','lines','addressed_callees','function','file','missing'])
    w.writerows(out)
c=collections.Counter(min(x[0],3) for x in out)
print('typed candidates:',len(out),'by missing addressed callees (3=3+):',dict(sorted(c.items())))
print('ready lines total:',sum(int(x[3]) for x in out if x[0]==0))
