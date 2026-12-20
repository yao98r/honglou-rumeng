"""Select the second-unit camera for each identical story/time/weather key.
The main plan is immutable. A user-supplied mapping picks one take (0-based index)
or explicitly keeps the first-unit source (-1). Every replacement must exist
and decode in the correct aspect ratio, with independent image measurements.
"""
from castbook import *
from concurrent.futures import ThreadPoolExecutor
import lenscheck,inspectshots,sys,math,collections,argparse,re
from pathlib import Path
Q=ROOT/'qa'
PLAN=UE/'Utilities/RubyFilm'
book=ROOT/'retakes.json'
def read(f):return json.loads(f.read_bytes())
def get(f):return read(f)if f.exists()else{}
def stems(run):return read(PLAN/f'scenery-{run:03}.json')['shots']
def store(run):return SHOTS.parent/f'scenery-{run:03}'
def results(run):return Q/f'second-{run:03}.json'
def options(run):return PLAN/f'choices-{run:03}.json'
def base(s):return s.split('-r')[0]
def batch(run,start,end,draw=True):
 src=store(run)
 lenscheck.SHOTS=src
 shots=stems(run)[start:end if end>0 else None]
 plan=[v[0]for v in shots]
 assert len(plan)>0 and len(set(plan))==len(plan)
 data=get(results(run))
 print('Checking',run,start,len(shots),flush=True)
 with ThreadPoolExecutor(max_workers=2) as pool:
  for k in pool.map(lenscheck.metrics,plan):
   data[k['id']]=k
 save(results(run),data)
 errors=[k for k in plan if data[k].get('problem','') not in ['','review']]
 flags=[k for k in plan if 'problem' in data[k]]
 print('CAMERA',run,'shots',len(shots),'warnings',len(flags),flags[:10],'rejects',errors,flush=True)
 if draw and not errors:inspectshots.sheet(plan,src,col=5,rows=40,frame=91,ww=205,name=f'plates{run}-{start}')
 if errors:raise ValueError(errors[:4])
def rank(q):
 if 'dark'not in q:return -999.
 lo=math.log(max(.15,q['mean'])/47.)
 hi=math.log(max(.15,q['mean'])/187.)
 return .5*math.log(max(.013,q['detail']))-2.7*q['dark']-2.4*q['bright']+.17*math.log(max(.016,q['change']))+min(lo,0.)-max(hi,0.)-.63*int('problem'in q)
def apply(run,publish=False):
 shots=stems(run);data=get(results(run))
 original={s[0]:s for s in read(PLAN/'Lenses.json')['shots']}
 raw={t['id']:t for p in Q.glob('footage-*.json')for t in read(p)}
 groups=collections.defaultdict(list)
 baseMap=get(book)
 for s in shots:
  k=base(s[0])
  assert k in original and s[1:4]+s[6:8]==original[k][1:4]+original[k][6:8]
  assert s[0]in data and data[s[0]].get('problem','') in ('','review')
  groups[k].append(s[0])
 overrides=get(options(run))
 assert not (overrides.keys()-groups.keys()),overrides.keys()-groups.keys()
 record={};picked=0;suspect=[]
 for k,group in groups.items():
  a=rank(raw.get(k,{}))
  best=max(group,key=lambda x:rank(data[x]));b=rank(data[best])
  delta=b-a
  warnings=[]
  if b<-1.1 or 'problem' in data[best]:warnings.append('light')
  if delta<-.74:warnings.append('loss')
  if data[best]['detail']<5: warnings.append('low detail')
  if data[best]['change']<2.5:warnings.append('motion')
  if k in overrides:
   v=overrides[k]
   if v==-1:best=None
   elif isinstance(v,int):best=group[v]
   else:
    assert v in group;best=v
  elif warnings and (b<a-.23 or data[best]['detail']<3):
   suspect.append(k)
   best=None
  if best:
   if len(group)>1 and warnings and k not in overrides:suspect.append(k)
   path=store(run)/(best+'.mp4')
   assert path.stat().st_size>16384
   picked+=1;baseMap[k]=path.relative_to(SHOTS.parent).as_posix()
  elif baseMap.get(k,'').startswith(f'scenery-{run:03}/'):baseMap.pop(k)
  record[k]=dict(pick=best,old=round(a,3),delta=round(delta,3),variants=group,notes=warnings)
 save(Q/f'proposal-{run}.json',dict(record=record,holds=suspect))
 if publish:save(book,baseMap)
 print('Total',len(groups),'selected',picked,'manual review',len(suspect),suspect[:14],'all',len(baseMap),'published',publish)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('run',type=int)
 p.add_argument('--start',type=int,default=0);p.add_argument('--end',type=int,default=-1)
 p.add_argument('--pick',action='store_true');p.add_argument('--publish',action='store_true')
 p.add_argument('--no-contact',action='store_true')
 args=p.parse_args()
 if args.pick or args.publish:apply(args.run,args.publish)
 else:batch(args.run,args.start,args.end,not args.no_contact)

