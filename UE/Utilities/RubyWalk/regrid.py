"""Rebuild UE walk data from heightfields after the static geometry survey.
No live game or save files touched. Supply --commit to install the verified result.
"""
from connect import graph,grid,BASE_H,RES,W,H
from collections import Counter
from pathlib import Path
import argparse, json, struct, io, zlib, numpy as np, hashlib
from scipy.ndimage import binary_dilation
base=Path(__file__).resolve().parent
raw=base/'Source'
project=base.parents[1]
dest=project/'Content'/'Honglou'/'Data'
out=project/'Saved'/'RubyClearance'
out.mkdir(exist_ok=True,parents=True)
args=argparse.ArgumentParser()
args.add_argument('--commit',action='store_true')
args.add_argument('--narrow',action='store_true')
options=args.parse_args()
def pack(x):return json.dumps(x,separators=(',',':'),ensure_ascii=False).encode('utf8')
garden=json.loads((raw/'base.json').read_bytes())
tests=json.loads((raw/'tests.json').read_bytes())['tests']
def load():
 with (raw/'floor.hb').open('rb')as f:
  for level in range(2):
   n,l=struct.unpack('<II',f.read(8))
   yield np.frombuffer(zlib.decompress(f.read(n)),dtype='<u2').reshape(H,W).copy()
def clip(a,hits,l):
 # A single stair riser or projecting step below the knee is not a wall.
 # Low obstacles over 16 cm remain blocked on terrain outside approach steps.
 surf=hits[:,2].astype('int32')>>12
 hard=(hits[:,7]>=0)|(hits[:,9]>=0)|(hits[:,10]>=0)
 rise=(hits[:,3]>=30)|((surf<=2)&(hits[:,3]>16))
 hits=hits[hard|rise|(hits[:,3]<-16)]
 # First projecting tread of the east stair at Daming Palace. The stone
 # plinth and the tread overlap at this row. Walk on the top oak surface.
 if l==0:
  stair=(hits[:,1]==2042)&(hits[:,0]>=4176)&(hits[:,0]<4180)
  assert stair.sum()==4 and (hits[stair,8]==11).all()
  a[2042,4176:4180]=(8<<12)+BASE_H+51
  a[2041,4176:4180]=(8<<12)+BASE_H+53
  hits=hits[~stair]
 x,z=hits[:,:2].astype('int32').T
 mask=np.zeros_like(a,dtype=bool)
 mask[z,x]=True
 # Include the second endpoint of a crossed eye-height segment.
 e=hits[:,9]>=0;s=hits[:,10]>=0
 mask[z[e],x[e]+1]=True
 mask[z[s]+1,x[s]]=True
 if l==0 and not options.narrow:
  # Widen exterior obstructions only. Retain passable narrow interiors.
  outcrop=[i for i,k in enumerate(garden['models'])if k=='jing_ram' or k.startswith('rock') or k.startswith('bank_') or k in ('pine','plum','scholar_tree','ginkgo','taihu')]
  block=np.isin(hits[:,[4,7,9,10]],outcrop).any(axis=1)
  p=np.zeros_like(a,dtype=bool)
  p[z[block],x[block]]=True
  # Do not expand the safety band into a known, measured view point.
  halo=binary_dilation(p)
  for test in tests:
   if test['level']==l:
    xx,zz=grid(test['x'],test['z'])
    halo[zz,xx]=False
  mask|=halo
 a[mask]=0
 print('level',l,'removed',int(mask.sum()),'usable',int((a>0).sum()))
 return mask
def save(layers,network):
 rc,edges,locate,comp,main=network
 blob=io.BytesIO()
 for part in (*layers,rc,edges):
  c=zlib.compress(np.ascontiguousarray(part),3)
  blob.write(struct.pack('<II',len(c),part.nbytes));blob.write(c)
 blob.write(struct.pack('<I',len(rc)))
 blob.write((comp==main).astype('B').tobytes())
 return blob.getvalue()
layers=list(load())
removed=[clip(layer,np.load(raw/f'hits-{l}.npz')['exceptions'],l)for l,layer in enumerate(layers)]
net=graph(layers,garden)
rc,edges,locate,comp,main=net
failed=[]; stats=Counter()
for row in tests:
 kind=row['group'];i=row['idx'];l=row['level']
 x,z=row['x'],row['z']
 if kind=='poi':
  p=garden['places'][i];x,z=p['x'],p['z']
 elif kind=='room':
  p=garden['rooms'][i];x,h,z,_=p['target']
 elif kind=='door':
  p=garden['doors'][i];x,z=p['x'],p['z']
 ix,iz=grid(x,z)
 uid=locate(ix,iz,l)
 if uid<0 or comp[uid]!=main:
  failed.append(dict(group=kind,i=i,name=row['name'],x=x,z=z,l=l,masked=bool(removed[l][iz,ix]),uid=uid))
  continue
 h=round(((int(layers[l][iz,ix])&4095)-BASE_H)/64,4)
 stats[kind]+=1
 row.update(id=uid,x=x,z=z,y=h)
 if kind=='poi':p.update(node=uid,h=h)
 if kind=='room':p.update(target=[x,h,z,uid])
print('counts',dict(stats),'failed',len(failed),failed[:5])
evidence=dict(tests=tests,walkable=stats,unresolved=failed,removed=[int(m.sum())for m in removed],nodes=len(rc),arcs=len(edges))
(out/'walk.json').write_bytes(pack(evidence))
if failed:raise SystemExit(2)
result=save(layers,net)
files={'paths.hb':result,'garden.json':pack(garden)}
for k,value in files.items():
 print(k,len(value),hashlib.sha256(value).hexdigest())
 (out/k).write_bytes(value)
if options.commit:
 for k,value in files.items():(dest/k).write_bytes(value)
 print('Installed UE clearance grid.')
