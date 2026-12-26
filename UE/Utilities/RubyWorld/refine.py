"""Apply authored changes to UE meshes. Index order, slot masks and placements are fixed.
The pristine data for changed records is kept separately so the job is repeatable.
"""
from pathlib import Path
import argparse, sys, json, struct, hashlib, zlib, os, time
import numpy as np
import boats
here=Path(__file__).resolve().parent
project=here.parents[1]
src=here/'Source'
bank=src/'World.rbg'
info=src/'world.json'
store=src/'Originals'
def digest(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def inspect(raw,mask):
 slots={};k=4;vs=ts=0
 for _ in range(struct.unpack_from('<I',raw)[0]):
  mode,v,n=struct.unpack_from('<3I',raw,k);k+=12
  assert 0<=mode<8 and mode not in slots and n%3==0 and n>0 and v>=3
  pts=np.frombuffer(raw,'<f4',v*14,k).reshape(v,14);k+=56*v
  t=np.frombuffer(raw,'<u4',n,k);k+=4*n
  assert t.max()<v and np.isfinite(pts).all()
  assert np.abs((pts[:,3:6]**2).sum(1)-1).max()<.001
  assert np.isfinite(pts[:,8:10]).all()
  slots[mode]=n//3;vs+=v;ts+=n//3
 assert sum(1<<s for s in slots)==mask and k==len(raw)
 return vs,ts,slots
def main(args):
 store.mkdir(exist_ok=True)
 meta=json.loads(info.read_bytes())
 assert digest(bank)==meta['files'][bank.name], 'Geometry checksum differs from inventory.'
 import pearl
 jobs=[boats]
 if args.pearl:jobs.append(pearl)
 if args.inlay:args.qin=True
 if args.qin:
  sys.path.insert(0,str(here.parent/'RubyQin'))
  import ruby_qin
  ruby_qin.prepare(project)
  jobs.append(ruby_qin)
 if args.inlay:
  sys.path.insert(0,str(here.parent/'RubyInlay'))
  import ruby_inlay
  ruby_inlay.prepare(project)
  jobs.append(ruby_inlay)
 oldkeys={int(q['asset'])for q in meta.get('refinements',[])}
 tmp=bank.with_suffix('.revised')
 rev=[];start=time.time()
 with bank.open('rb')as f,tmp.open('wb')as dest:
  header=f.read(12);dest.write(header)
  assert struct.unpack('<4sII',header)==(b'RGB5',2,len(meta['records']))
  for i,m in enumerate(meta['records']):
   head=f.read(24)
   uid,flags,mask,n,p,crc=struct.unpack('<6I',head)
   payload=f.read(p)
   assert (uid,flags,mask,crc)==(m['asset'],m['flags'],m['mask'],m['crc']) and uid==i
   target=store/f'{i:05}.z'
   keep_other=not args.qin and (args.pearl or m['key'] not in ('boat_0','boat_1'))
   if (i in pearl.BASE and not args.pearl) or (i not in pearl.BASE and keep_other):
    if i in oldkeys:rev.extend(r for r in meta['refinements']if r['asset']==i)
    dest.write(head+payload);continue
   original=target.read_bytes() if target.exists() else payload
   base=zlib.decompress(original)
   raw=base
   for job in jobs:raw=job.patch(i,m,raw)
   if raw==base and i not in oldkeys:
    dest.write(head+payload);continue
   if not target.exists():target.write_bytes(payload)
   old=inspect(zlib.decompress(payload),mask)
   total,triangles,values=inspect(raw,mask)
   delta=triangles-old[1]
   stats=meta['stats']
   stats['vertices']+=total-old[0]
   stats['triangles']+=delta
   stats['expanded_triangles']+=delta*(meta['instances'].get(m['key'],0)if i<stats['models']else 1)
   for key,value in values.items():meta['triangles_by_slot'][str(key)]+=value-old[2][key]
   c=zlib.crc32(raw)
   m.update(crc=c,vertices=total,triangles=triangles)
   b=zlib.compress(raw,4)
   dest.write(struct.pack('<6I',uid,flags,mask,len(raw),len(b),c));dest.write(b)
   if raw!=base:rev.append(dict(asset=i,name=m['key'],original=zlib.crc32(base),crc=c))
  assert not f.read(1)
 meta['refinements']=rev
 meta['files'][bank.name]=digest(tmp)
 assert sum(r['triangles']for r in meta['records'])==meta['stats']['triangles']==sum(meta['triangles_by_slot'].values())
 assert sum(r['vertices']for r in meta['records'])==meta['stats']['vertices']
 patch=info.with_suffix('.new')
 patch.write_text(json.dumps(meta,ensure_ascii=False,separators=(',',':')),encoding='utf-8')
 print('revised',len(rev),'assets',rev[:2],round(time.time()-start,1),meta['files'][bank.name])
 if args.inlay:
  print('Inlay application:',len(ruby_inlay.REPORT['assets']),ruby_inlay.REPORT['tags'],flush=True)
  (here.parent/'RubyInlay'/'details.json').write_text(json.dumps(ruby_inlay.REPORT,ensure_ascii=False,indent=1),'utf-8')
 if args.commit:
  tmp.replace(bank)
  patch.replace(info)
  print('Replaced verified geometry bank and manifest.')
if __name__=='__main__':
 ap=argparse.ArgumentParser()
 ap.add_argument('--pearl',action='store_true',help='Replace both chapter-one plants only, unless combined with --qin/--inlay')
 ap.add_argument('--inlay',action='store_true')
 ap.add_argument('--qin',action='store_true')
 ap.add_argument('--commit',action='store_true')
 main(ap.parse_args())
