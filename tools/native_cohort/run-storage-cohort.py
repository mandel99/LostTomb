import pathlib,os,json,struct,time,random
D=pathlib.Path(os.environ['TEMP'])/'losttomb-ghidra-native-comparison'
ns={'__name__':'storage_common'};p=D/'compare-placement.py';exec(compile(p.read_text().replace('placement-fixture.dll','storage-fixture.dll'),str(p),'exec'),ns)
call,chunk,DLL,EXPORT,REG=[ns[n] for n in ['call','chunk','DLL','EXPORT','REG']]
CASE=0x200f0000;SP=0x30010000;ENTRY=0x45bb50;NB=48;NS=16
TYPES=[0x47,0x48,0xb7,0xd5,0xde,0xe1,0xe3,0xe4,0xe5,0xe6,0xea,0xeb,0xec,0x1d,0x05,0x70]
def world(rng,resource):
 b=bytearray(NB*0x108);s=bytearray(NS*0xc4);used=list(range(2,NB));rng.shuffle(used)
 for i in range(1,NB):
  o=i*0x108;struct.pack_into('<B',b,o,rng.choice([1,1,1,0,2]));struct.pack_into('<hh',b,o+6,rng.randrange(0,228),rng.randrange(0,228))
  struct.pack_into('<hh',b,o+0x10,rng.choice([0x48,0x48,0x47,0x1d,0x05]),rng.choice([resource,resource,rng.randrange(0,14)]))
  b[o+0x14]=rng.choice([1,1,2]);struct.pack_into('<h',b,o+0x20,rng.choice([-1,0,3,17,40]))
  struct.pack_into('<hh',b,o+0x26,rng.randrange(0,228),rng.randrange(0,228));struct.pack_into('<h',b,o+0x3a,rng.choice([0,0,-1,rng.randrange(1,NB)]))
  struct.pack_into('<h',b,o+0x3c,rng.choice([0,0,100,200,300,400,-5]))
  for r in range(14):struct.pack_into('<h',b,o+0x56+r*2,rng.choice([0,399,400,800]))
  b[o+0xc1]=rng.randrange(0,NS)
 for yard in rng.sample(range(1,NB),8):
  part=yard
  for k in range(rng.randrange(0,9)):
   nxt=rng.randrange(1,NB);struct.pack_into('<h',b,part*0x108+0x3a,nxt);part=nxt
 count=rng.randrange(0,NS)
 for i in range(1,NS):
  o=i*0xc4;struct.pack_into('<h',s,o,rng.choice([0,rng.randrange(1,NB),rng.randrange(1,NB)]));s[o+4]=rng.choice([1,1,0])
  for r in range(0x24):s[o+6+r]=rng.choice([0,1,2,3])
 return b,s,count
cases=[];rng=random.Random(4569936)
for i in range(400):
 resource=rng.choice([0,1,2,5,8,9,10,13]);b,s,count=world(rng,resource)
 bid=rng.randrange(1,NB);struct.pack_into('<h',b,bid*0x108+0x10,rng.choice(TYPES))
 cases.append({'label':f'r{i}','b':b,'s':s,'count':count,'building':bid,'resource':resource,'require':rng.choice([0,1,0x100,-1]),'player':rng.choice([0,1]),'stock':rng.choice([0,0,0,0,5])})
def execute(c):
 pl=bytearray(2*0x49d8);struct.pack_into('<i',pl,c['player']*0x49d8+0x2a88+c['resource']*4,c['stock'])
 w=[chunk(0x7999d8,bytes(c['b'])),chunk(0x7900bc,bytes(c['s'])),chunk(0x78d788,struct.pack('<i',c['count'])),chunk(0xea1870,bytes(pl)),chunk(0xeaac28,struct.pack('<I',c['player'])),chunk(0xd3b4e0,struct.pack('<ii',0x5151,0x6161)),chunk(0xd3b4f8,struct.pack('<ii',0x7171,0x8181)),chunk(CASE,struct.pack('<iii',c['building'],c['resource'],c['require']))]
 watch=[{'address':'d3b4e0','size':8},{'address':'d3b4f8','size':8}]
 def req(e,wr,a):return {'entry':f'{e:x}','stop':'40000000','max_steps':400000,'timeout_ms':30000,'registers':REG,'writes':wr+[chunk(SP,struct.pack('<I',0x40000000)+b''.join(struct.pack('<I',x&0xffffffff) for x in a))],'watch':watch}
 a=call(req(ENTRY,w,[c['building'],c['resource'],c['require']]));b=call(req(EXPORT['fixture_run'],DLL+w,[CASE]));issues=[]
 if not a.get('ok') or not b.get('ok'):issues.append(['execution',a.get('error'),b.get('error'),a.get('pc'),b.get('pc')])
 else:
  if a['registers']['EAX']!=b['registers']['EAX']:issues.append(['result',a['registers']['EAX'],b['registers']['EAX']])
  if a['memory']!=b['memory']:issues.append(['memory',[(x['address'],x['sha256'][:12],y['sha256'][:12]) for x,y in zip(a['memory'],b['memory']) if x!=y]])
  for n in ['EBX','ESI','EDI','EBP']:
   if a['registers'][n]!=REG[n] or b['registers'][n]!=REG[n]:issues.append(['nonvolatile',n])
  if int(a['registers']['ESP'],16)!=SP+4 or int(b['registers']['ESP'],16)!=SP+4:issues.append(['cleanup'])
 return {'label':c['label'],'passed':not issues,'issues':issues,'eax':a.get('registers',{}).get('EAX')}
results=[];began=time.monotonic();fails=0
for i,c in enumerate(cases):
 r=execute(c);results.append(r)
 if not r['passed']:
  fails+=1
  if fails<=5:print(json.dumps({'failed':c['label'],'issues':r['issues']})[:600],flush=True)
nz=sum(1 for r in results if r['eax'] not in (None,'0'))
(D/'storage-cohort-results.json').write_text(json.dumps(results));summary={'cases':len(cases),'passed':sum(x['passed'] for x in results),'nonzero_results':nz,'entries':['0045bb50'],'seconds':round(time.monotonic()-began,1)};(D/'storage-cohort-summary.json').write_text(json.dumps(summary));print(json.dumps(summary));assert all(x['passed'] for x in results)
