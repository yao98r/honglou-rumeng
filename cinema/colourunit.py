"""Camera list and non-destructive inspection of the retake for corrected wood, tile and leaf colours."""
from filmcut import *
import collections
from concurrent.futures import ThreadPoolExecutor
import lenscheck
PLAN=UE/'Utilities/RubyFilm'
older=SH/'prior-tint.json'
def unit(n):return SHOTS.parent/f'scenery-{n:03}'
def route(n):return PLAN/f'scenery-{n:03}.json'
def source():
 base=get(PLAN/'Lenses.json')['shots']
 byname={v[0]:v for v in base}
 for k in [3,4,5]:
  byname.update({r[0]:r for r in get(route(k))['shots']})
 if not older.exists():save(older,get(RETAKES))
 sel=get(older)
 return {v[0]:byname[Path(sel[v[0]]).stem if v[0] in sel else v[0]] for v in base}
def write(n):
 assert not route(n).exists()and not list(unit(n).glob('*.mp4'))
 mapping=source();used=collections.defaultdict(list)
 for b,i in orders():
  for k,bg in zip(one(b,i),choose(b,i)):
   if (EXTRA/(k+'.mp4')).exists():continue
   used[bg.stem].append([b['n'],b['ordinal'],i])
 assert set(used).issubset(mapping)
 def importance(k):
  a=used[k];c=min(t[0] for t in a);h=mapping[k][2];indoor=mapping[k][6]
  return (c if c>=17 else c+120, -len(a),h,indoor,k)
 names=sorted(used,key=importance)
 out=[]
 for name in names:
  q=list(mapping[name]);q[0]=name+'-c'+str(n);out.append(q)
 assert len(set(r[0]for r in out))==len(out)
 save(route(n),dict(shots=out))
 save(SH/f'tint-queue{n}.json',{k:used[k]for k in names})
 print('CINEMA',len(out),sum(len(t)for t in used.values()),'uses',sum(v[6]>0 for v in out),'inside',len(mapping)-len(out),'superseded by inserts',flush=True)
 print('range',[sum(17<=min(a[0]for a in used[k])<i for k in names)for i in (24,36,60,96,121)],flush=True)
def audit(n,first,end,apply,keep,allow):
 pairs=get(route(n))['shots'];names=[r[0]for r in pairs[first:end]]
 lenscheck.SHOTS=unit(n);proofs=[]
 with ThreadPoolExecutor(max_workers=2)as pool:
  for r in pool.map(lenscheck.metrics,names):proofs.append(r)
 alert=[r for r in proofs if 'problem'in r]
 print('VIEWED',len(proofs),'check',len(alert),[x['id'] for x in alert][:12],flush=True)
 save(SH/f'color-{n}-{first}-{end}.json',proofs)
 if not apply:return
 picks=get(RETAKES)
 changed=[]
 for p in proofs:
  name=p['id'];key=name.rsplit('-c',1)[0]
  if 'problem'in p and not (p['problem']=='review' and key in allow):continue
  if key in keep:continue
  item=f'scenery-{n:03}/'+name+'.mp4'
  if picks.get(key)!=item:
   picks[key]=item;changed.append(key)
 assert all((SHOTS.parent/d).is_file()for d in picks.values())
 tmp=RETAKES.with_suffix('.swap.json');save(tmp,picks)
 assert get(tmp)==picks
 os.replace(tmp,RETAKES)
 print('PUBLISH',len(changed),'using new colour',sum(v.startswith(unit(n).name+'/')for v in picks.values()),flush=True)
if __name__=='__main__':
 parser=argparse.ArgumentParser()
 parser.add_argument('--run',type=int,default=6);parser.add_argument('--first',type=int,default=0);parser.add_argument('--end',type=int,default=2000)
 parser.add_argument('--write',action='store_true');parser.add_argument('--apply',action='store_true')
 parser.add_argument('--keep',default='');parser.add_argument('--allow',default='')
 a=parser.parse_args()
 if a.write:write(a.run)
 else:audit(a.run,a.first,a.end,a.apply,set(a.keep.split(',')),set(a.allow.split(',')))
