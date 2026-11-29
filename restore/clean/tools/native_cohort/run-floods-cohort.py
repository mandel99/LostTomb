import pathlib,os,json,struct,time,random
D=pathlib.Path(os.environ['TEMP'])/'losttomb-ghidra-native-comparison'
ns={'__name__':'floods_common'};p=D/'compare-placement.py';exec(compile(p.read_text().replace('placement-fixture.dll','floods-fixture.dll'),str(p),'exec'),ns)
call,chunk,DLL,EXPORT,REG=[ns[n] for n in ['call','chunk','DLL','EXPORT','REG']]
N=51984;G=228;CASE=0x200f0000;SP=0x30010000;WORLD=0xd05720;HEAP=0x20200000;BASE=1000
ENTRY={0:0x468590,1:0x4becc0,2:0x4beb90}
BUILDING_TYPES={1:0x8a,2:5,3:0x8a,4:0x70}
def grids():return {'terrain':bytearray(N*4),'images':bytearray(N*4),'ids':bytearray(N*2),'foot':bytearray(N),'visited':bytearray(N)}
def setcanal(g,t,image=BASE+0x40,bid=0,blocked=False,foot=0):
 v=0x100|(4 if blocked else 0);struct.pack_into('<I',g['terrain'],t*4,v);struct.pack_into('<I',g['images'],t*4,image);struct.pack_into('<h',g['ids'],t*2,bid);g['foot'][t]=foot
def blob(g,rng,x0,y0,w,h,p,blocked=0.0,visited=0.0):
 for y in range(y0,y0+h):
  for x in range(x0,x0+w):
   t=y*G+x
   if rng.random()<p:
    setcanal(g,t,BASE+rng.randrange(0,0x70),rng.choice([0,0,0,1,2,3,4]),rng.random()<blocked,rng.choice([0,0,0x80]))
    if rng.random()<visited:g['visited'][t]=1
   elif rng.random()<0.2:struct.pack_into('<I',g['terrain'],t*4,rng.choice([0,4,0x40,0x1000000]))
def buildings():
 b=bytearray(8*0x108)
 for i,t in BUILDING_TYPES.items():struct.pack_into('<h',b,i*0x108+0x10,t);b[i*0x108+0x35]=i&1
 return b
cases=[]
def add(label,op,g,tile=0,world=None):cases.append({'label':label,'op':op,'g':g,'tile':tile,'world':world})
rng=random.Random(20261129)
g=grids();add('no_canal',0,g,100*G+100)
g=grids();setcanal(g,100*G+100);add('single',0,g,100*G+100)
g=grids();setcanal(g,100*G+100,BASE+0x2f);add('single_below_threshold',0,g,100*G+100)
g=grids();setcanal(g,100*G+100,bid=2);add('single_other_building',0,g,100*G+100)
g=grids();setcanal(g,100*G+100,foot=0x80);add('single_footprint',0,g,100*G+100)
g=grids();[setcanal(g,100*G+x) for x in range(90,131)];add('line',0,g,100*G+110)
g=grids();[setcanal(g,y*G+100) for y in range(60,141)];add('column',0,g,100*G+100)
g=grids();setcanal(g,100*G+100,blocked=True);setcanal(g,100*G+101);add('blocked_start',0,g,100*G+100)
g=grids();[setcanal(g,100*G+x,blocked=(x==105)) for x in range(95,116)];add('blocked_inside',0,g,100*G+95)
g=grids();[setcanal(g,y*G+x) for y in range(40,76) for x in range(40,76)];add('square36_queue_wrap',0,g,58*G+58)
g=grids();[setcanal(g,y*G+x) for y in range(5,223) for x in range(100,104)];add('long_band',0,g,100*G+101)
for i in range(14):
 g=grids();x0,y0=rng.randrange(5,150),rng.randrange(5,150);w,h=rng.randrange(5,70),rng.randrange(5,70)
 blob(g,rng,x0,y0,w,h,rng.choice([0.4,0.6,0.8,0.95]),rng.choice([0,0,0.05]),rng.choice([0,0.1]))
 t=(y0+h//2)*G+x0+w//2;setcanal(g,t);add(f'blob{i}',0,g,t)
TILE=0x200f0100
for label,mode in [('canal',0),('visited',1),('dry',2),('blocked',3)]:
 g=grids();[setcanal(g,100*G+x,blocked=(mode==3 and x==100)) for x in range(100,110)]
 if mode==1:g['visited'][100*G+100]=1
 if mode==2:struct.pack_into('<I',g['terrain'],(100*G+100)*4,0x40)
 add('fill_at_'+label,1,g,100*G+100)
def world_case(label,current,lists,rng):
 g=grids();items=[];links=bytearray(0x4000);tiles=bytearray(0x4000);li=0;ti=0;world={}
 for idx,spec in lists.items():
  count,offsets=spec;prev=0;head=0
  for o in offsets:
   la=HEAP+li*16;li+=1
   if o is None:item=0
   else:
    item=HEAP+0x4000+ti*32;struct.pack_into('<3I',tiles,ti*32,WORLD+0x32c64+idx*28,0,o);ti+=1
   struct.pack_into('<4I',links,la-HEAP,0,prev,0,item)
   if prev:struct.pack_into('<I',links,prev-HEAP,la)
   else:head=la
   prev=la
  world[idx]=(count,head)
 for idx in range(30):
  for o in [o for o in lists.get(idx,(0,[]))[1] if o is not None]:
   x,y=o%G,o//G;[setcanal(g,(y+dy)*G+x+dx) for dy in range(-1,2) for dx in range(-3,4) if rng.random()<0.8];setcanal(g,o)
 g['links']=bytes(links)+bytes(tiles);g['world']=world;g['current']=current
 add(label,2,g,0,True)
for current in [0,5,27,28,29,30,35]:
 lists={}
 for idx in [min(current,29),current+1,current+2]:
  if idx<30:lists[idx]=(1,[rng.randrange(20,200)*G+rng.randrange(20,200) for _ in range(rng.randrange(1,4))])
 world_case(f'lists_current{current}',current,lists,rng)
world_case('list_count_zero',3,{3:(0,[100*G+100]),4:(1,[120*G+120])},rng)
world_case('list_null_item_breaks',3,{3:(1,[100*G+100,None,120*G+120])},rng)
world_case('list_empty_head',3,{3:(1,[]),5:(1,[60*G+60])},rng)
def execute(c):
 g=c['g'];op=c['op']
 w=[chunk(0xaf598c,bytes(g['terrain'])),chunk(0xb7482c,bytes(g['images'])),chunk(0xb4e6fc,bytes(g['ids'])),chunk(0xb285cc,bytes(g['foot'])),chunk(0xae8e7c,bytes(g['visited'])),chunk(0x7999d8,buildings()),chunk(0xf56b84,struct.pack('<i',BASE)),chunk(0x78c40c,struct.pack('<ii',7,9)+bytes(4000)),chunk(0xbc9768,struct.pack('<I',0x11223344))]
 watch=[(0xaf598c,N*4),(0xb7482c,N*4),(0xae8e7c,N),(0x7999d8,8*0x108),(0x78c40c,8+4000),(0xbc9768,4)]
 ecx=0x20000000;args=[]
 if op==0:args=[c['tile']]
 if op==1:w.append(chunk(TILE,struct.pack('<3I',0,0,c['tile'])));ecx=TILE
 if op==2:
  wb=bytearray(0x32fb0)
  for idx,(count,head) in g['world'].items():struct.pack_into('<i',wb,0x32c64+idx*28,count);struct.pack_into('<I',wb,0x32c64+idx*28+0x10,head)
  struct.pack_into('<i',wb,0x32fac,g['current']);w+=[chunk(WORLD,bytes(wb)),chunk(HEAP,g['links'])];ecx=WORLD;watch.append((WORLD+0x32c40,0x370))
 w.append(chunk(CASE,struct.pack('<IiII',op,c['tile'],TILE,WORLD)))
 def req(entry,writes,a,regs):return {'entry':f'{entry:x}','stop':'40000000','max_steps':8000000,'timeout_ms':60000,'registers':regs,'writes':writes+[chunk(SP,struct.pack('<I',0x40000000)+b''.join(struct.pack('<I',x&0xffffffff) for x in a))],'watch':[{'address':f'{x:x}','size':n} for x,n in watch]}
 rn=dict(REG);rn['ECX']=f'{ecx:x}'
 a=call(req(ENTRY[op],w,args,rn));b=call(req(EXPORT['fixture_run'],DLL+w,[CASE],dict(REG)));issues=[]
 if not a.get('ok') or not b.get('ok'):issues.append(['execution',a.get('error'),b.get('error'),a.get('pc'),b.get('pc')])
 else:
  if a['memory']!=b['memory']:issues.append(['memory',[(x['address'],x['sha256'],y['sha256']) for x,y in zip(a['memory'],b['memory']) if x!=y]])
  for n in ['EBX','ESI','EDI','EBP']:
   if a['registers'][n]!=REG[n] or b['registers'][n]!=REG[n]:issues.append(['nonvolatile',n])
  if int(a['registers']['ESP'],16)!=SP+4 or int(b['registers']['ESP'],16)!=SP+4:issues.append(['cleanup',a['registers']['ESP'],b['registers']['ESP']])
 return {'label':c['label'],'native_entry':f'{ENTRY[op]:08x}','passed':not issues,'issues':issues,'native_steps':a.get('steps'),'C_steps':b.get('steps')}
results=[];began=time.monotonic()
for i,c in enumerate(cases):
 r=execute(c);results.append(r)
 if not r['passed']:print(json.dumps({'failed':c['label'],'issues':r['issues']})[:1800],flush=True)
 if i%10==0:print(f'Compared {i+1}/{len(cases)} cases in {time.monotonic()-began:.1f}s',flush=True)
(D/'floods-cohort-results.json').write_text(json.dumps(results));summary={'cases':len(cases),'executed':len(results),'passed':sum(x['passed'] for x in results),'entries':sorted({x['native_entry'] for x in results}),'seconds':round(time.monotonic()-began,1)};(D/'floods-cohort-summary.json').write_text(json.dumps(summary));print(json.dumps(summary));assert all(x['passed'] for x in results)
