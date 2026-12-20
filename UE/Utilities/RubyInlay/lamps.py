"""A second lighting pass on the high-detail rooms. Place small hanging lanterns
against the measured undersides of opaque beams / ceilings, within the original
instance layer (LOD 1), together with matching warm light sources. Preserve
all original transforms. The selected subset excludes ruins and open sites.
Run dry first. Use a backup of World.rbi, garden.json and world.json as input."""
from pathlib import Path
from collections import Counter,defaultdict
import argparse,json,math,struct,zlib,hashlib,sys
import numpy as np
here=Path(__file__).resolve().parent
project=here.parents[1]
content=project/'Content'/'Honglou'/'Data'
src=project/'Utilities'/'RubyWorld'/'Source'
sys.path.insert(0,str(here.parent/'RubyQin'))
from ruby_qin import TILE,POSE,parts,raw_assets,world,xyz,sub
header=struct.Struct('<4s6I')
PAPER=34
def sig(data):return hashlib.sha256(data).hexdigest()
def load(backup):
 rbi=(backup/'World.rbi').read_bytes()
 garden=json.loads((backup/'garden.json').read_bytes())
 world_meta=json.loads((backup/'world.json').read_bytes())
 assert garden['models'][PAPER]=='lantern' and sig(rbi)==world_meta['files']['World.rbi']
 assert zlib.crc32(rbi[:-4])==struct.unpack_from('<I',rbi,len(rbi)-4)[0]
 assert world_meta['files']['World.rbg']==json.loads((src/'world.json').read_bytes())['files']['World.rbg']
 return rbi,garden,world_meta

def decode(rbi):
 tag,ver,cell,models,records,tiles,span=header.unpack_from(rbi)
 assert (tag,ver,cell)==(b'RBI5',2,32)
 origin=header.size+8*records
 pos=origin+tiles*TILE.size
 assert len(rbi)==pos+span+4
 rows={}
 for i in range(tiles):
  x,z,l,f,n,p,b,groups,instances=TILE.unpack_from(rbi,origin+i*TILE.size)
  a=pos+p
  batches={}
  for k in range(groups):
   uid,count=struct.unpack_from('<2I',rbi,a);a+=8
   assert uid not in batches and count>=1
   batches[uid]=rbi[a:a+count*POSE.size];a+=count*POSE.size
  assert a==pos+p+b and instances==sum(len(v)//POSE.size for v in batches.values())
  assert (x,z,l)not in rows
  rows[x,z,l]=(f,n,batches)
 return rbi[:origin],rows

def triData(raw,ofs):
 for mode,n,count,offset,first,tri,end in parts(raw):
  if mode:continue
  v=np.frombuffer(raw,'<f4',14*n,first).reshape(-1,14)
  f=np.frombuffer(raw,'<u4',count,tri).reshape(-1,3)
  coords=np.stack((v[:,1],-v[:,0],v[:,2]),axis=1).astype(np.float64)*.01+ofs
  yield coords[f],v[f[:,0],8].astype(int)

def select(ids,g):
 # No additional flames over storage, livestock, kitchens, prisons or ruins.
 domestic=set('tea sitting banquet shop office guests passage study hall reception temple waiting plain_desk plain dining ritual guard prayer tavern sick music art rich master bed library bed_lin study_lin parlor altar living empty ceremony scholar home bedroom shrine bedroom archive judge school study_hall tax mirror sleep mandarin throne nursery hong hall_ding ancestral statue memorial guestroom'.split())
 lights=np.array([v[:3] for v in g['fires']])
 for k,r in enumerate(g['rooms']):
  if 'wall_h'not in r or r['style'] not in domestic:continue
  if r['w']<2.78 or r['d']<2.78:continue
  if any(w in r['name'] for w in ('廢','遺址','荒','頹','空廊','柴','儲','牢','野','無人')):continue
  if ids and k+1292 not in ids:continue
  d=lights-np.array([r['x'],r['h'],r['z']])
  if np.any(((d[:,0]**2+d[:,2]**2)<2.85**2)&(d[:,1]>.61)&(d[:,1]<r['wall_h'])):continue
  yield k+1292,r

def ceiling(p,tri,keys):
 # Vertical ray from a clear point above head height.
 px,y,pz=p
 c=(tri[:,:,0].min(1)<px+.003)&(tri[:,:,0].max(1)>px-.003)&(tri[:,:,1].min(1)<pz+.003)&(tri[:,:,1].max(1)>pz-.003)&(tri[:,:,2].max(1)>y+2.17)
 t=tri[c]
 if not len(t):return None
 a=t[:,0];b=t[:,1]-a;d=t[:,2]-a;h=np.array([px,pz,0])-a
 def det(v,w):return v[:,0]*w[:,1]-v[:,1]*w[:,0]
 denom=det(b,d);ok=np.abs(denom)>.000008
 s=det(h,d)/np.where(ok,denom,1.);u=det(b,h)/np.where(ok,denom,1.)
 alt=a[:,2]+s*b[:,2]+u*d[:,2]-y
 height=np.where(ok&(s>=-.0001)&(u>=-.0001)&(s+u<=1.0001)&(alt>2.17),alt,np.inf)
 i=np.argmin(height)
 return None if not np.isfinite(height[i])else (float(height[i]),int(keys[c][i]))

def candidates(g,m,rows):
 around=defaultdict(list)
 for uid,room in select(set(),g):
  tx,tz=math.floor(room['x']/32),math.floor(room['z']/32)
  around[tx,tz].append((uid,room))
 ids={}
 for x,z in around:
  for l in range(4):
   f,n,_=rows.get((x,z,l),(0,0,{}))
   for i in range(f,f+n):
    if m['records'][i]['key'].endswith('_shell'):ids[i]=(x,z)
 geometry=defaultdict(list)
 for i,raw in raw_assets(project,ids,False):
  x,z=ids[i]
  geometry[x,z].extend(triData(raw,((x+.5)*32,(z+.5)*32,0.)))
 for tile,rooms in around.items():
  geom=geometry.pop(tile)
  if not geom: continue
  tri=np.concatenate([v[0]for v in geom]);keys=np.concatenate([v[1]for v in geom])
  for uid,room in rooms:
   dz=min(1.107,room['d']*.188)
   dx=room['w']*.097*(-1 if uid%2 else 1)
   for x,z in [(0,-dz),(dx,-.76*dz),(0,0),(0,dz),(-dx,.55*dz)]:
    pos=world(room,x,0.,z)
    tx,tz=math.floor(pos[0]/32),math.floor(pos[2]/32)
    if (tx,tz,1)not in rows:continue
    top=ceiling(pos,tri,keys)
    if not top:continue
    h,key=top
    if h<2.887 or h>room['wall_h']+.38:continue
    size=.74 if room['style']in ('master','bed_lin','rich','hall','banquet','throne','reception','office','empty')else .66
    if h-.864*size<2.34:continue
    y=room['h']+h-.86*size+.008
    yield dict(uid=uid,room=room['name'],building=room['building'],pos=(pos[0],y,pos[2]),attach=key,h=h,height=h-.86*size+.008,size=size,cell=(tx,tz))
    break

def prepare(backup,commit):
 rbi,g,m=load(backup)
 prefix,rows=decode(rbi)
 placed=list(candidates(g,m,rows))
 key=Counter(p['attach']for p in placed)
 print('Added',len(placed),'of',len(list(select(set(),g))),'ceilings',key.most_common(17),flush=True)
 print('Primary interiors',[(t['uid'],round(t['height'],2),t['attach']) for t in placed if t['uid']in {1364,1421,1475,1554,1588}],flush=True)
 (here/'lamps.json').write_text(json.dumps(placed,ensure_ascii=False,indent=1),'utf-8')
 if commit:save(rbi,g,m,prefix,rows,placed,backup)


def merge(prefix,rows,placed):
 body=bytearray();headerrows=bytearray()
 combined=defaultdict(list)
 for i in placed:
  x,y,z=i['pos'];u,v=i['cell'];s=i['size']
  combined[u,v,1].append(POSE.pack(((v+.5)*32-z)*100.,(x-(u+.5)*32)*100.,y*100.,0.,0.,0.,1.,s,s,s))
 additional=0
 for key,(first,count,batches) in rows.items():
  f=len(body);n=0
  batch=dict(batches)
  if key in combined:
   if PAPER not in batch:additional+=1
   batch[PAPER]=batch.get(PAPER,b'')+b''.join(combined.pop(key))
  for idx,payload in batch.items():
   size=len(payload)//POSE.size
   n+=size;body.extend(struct.pack('<II',idx,size));body.extend(payload)
  headerrows.extend(TILE.pack(*key,first,count,f,len(body)-f,len(batch),n))
 assert not combined
 data=bytearray(prefix)
 struct.pack_into('<I',data,24,len(body))
 data.extend(headerrows);data.extend(body)
 return data+struct.pack('<I',zlib.crc32(data)),additional

def audit(new,old,garden,base,placed,meta):
 original,rows=decode(old)
 revised,post=decode(new)
 assert original[:24]+original[28:]==revised[:24]+revised[28:]
 assert rows.keys()==post.keys()
 assert zlib.crc32(new[:-4])==struct.unpack_from('<I',new,len(new)-4)[0]
 extra=[];batches=instances=0
 for (x,z,l),(f,n,prev) in rows.items():
  a,b,latest=post[x,z,l]
  assert (a,b)==(f,n)
  assert not (latest.keys()-prev.keys()-{PAPER})
  assert all(latest[k]==v for k,v in prev.items()if k!=PAPER)
  before=prev.get(PAPER,b'');these=latest.get(PAPER,b'')
  assert these.startswith(before)
  for t in POSE.iter_unpack(these[len(before):]):
   assert l==1 and t[3:7]==(0.,0.,0.,1.) and all(.6<k<.76 for k in t[7:])
   extra.append(xyz(((x+.5)*32,0.,(z+.5)*32),t))
  batches+=len(latest);instances+=sum(len(x)//POSE.size for x in latest.values())
 assert batches==meta['stats']['batches'] and instances==meta['stats']['instances']
 assert len(extra)==len(placed) and len(extra)>=5
 assert all(base[k]==garden[k] for k in base if k!='fires')
 n=len(base['fires'])
 assert garden['fires'][:n]==base['fires']
 assert len(garden['fires'])==n+len(extra)
 points=np.array(extra);desired=np.asarray([t['pos']for t in placed])
 dist=np.linalg.norm(points[None,:]-desired[:,None],axis=-1)
 assert dist.min(1).max()<.00001 and np.unique(dist.argmin(1)).size==len(points)
 fires=np.array([p[:3]for p in garden['fires'][n:]])
 shift=fires-desired;assert np.abs(shift[:,[0,2]]).max()<1.e-5
 assert np.allclose(shift[:,1],[.368*t['size']for t in placed])
 assert min(x['height']for x in placed)>2.34
 print('PASS',len(extra),'independent new light pairs',instances,'instances',batches,'batches','max position error in cm',round(float(dist.min(1).max()*100.),6),flush=True)

def save(rbi,g,m,prefix,rows,placed,backup):
 new,extra=merge(prefix,rows,placed)
 origin=(backup/'garden.json').read_bytes()
 pristine=json.loads(origin)
 sources=[[p['pos'][0],p['pos'][1]+p['size']*.368,p['pos'][2],'lantern',p['size']]for p in placed]
 g['fires']+=sources
 dump=lambda d:json.dumps(d,ensure_ascii=False,separators=(',',':')).encode('utf-8')
 # Keep untouched fields exactly as delivered even for old manifests with special whitespace.
 import re
 cut=re.search(rb'"fires"\s*:\s*',origin)
 assert cut is not None
 c=cut.end();depth=0
 for j in range(c,len(origin)):
  if origin[j]==91:depth+=1
  elif origin[j]==93:depth-=1
  if depth==0:break
 updated=origin[:j]+b','+dump(sources)[1:-1]+origin[j:]
 assert json.loads(updated)==g
 meta=m
 stats=meta['stats']
 stats['instances']+=len(placed);stats['batches']+=extra
 stats['expanded_triangles']+=len(placed)*meta['records'][PAPER]['triangles']
 meta['instances']['lantern']+=len(placed)
 meta['runtime_lanterns']=dict(instances=len(placed),batches=extra,original_index=sig(rbi),original_garden=sig(origin),runtime_garden=sig(updated))
 meta['files']['World.rbi']=sig(new)
 audit(new,rbi,g,pristine,placed,meta)
 files=[(content/'World.rbi',new),(content/'garden.json',updated),(src/'world.json',dump(meta))]
 for target,data in files:
  if target.read_bytes() not in (data,(backup/target.name).read_bytes()):
   raise ValueError('Refuse to replace changed source '+str(target))
  f=target.with_suffix('.lantern-new');f.write_bytes(data)
  assert sig(f.read_bytes())==sig(data)
 for target,data in files:
  f=target.with_suffix('.lantern-new')
  f.replace(target)
  assert sig(target.read_bytes())==sig(data)
 audit((content/'World.rbi').read_bytes(),rbi,json.loads((content/'garden.json').read_bytes()),pristine,placed,json.loads((src/'world.json').read_bytes()))
 print('DONE',sig(new),sig(updated),flush=True)

if __name__=='__main__':
 parser=argparse.ArgumentParser();parser.add_argument('backup',type=Path)
 parser.add_argument('--commit',action='store_true')
 cfg=parser.parse_args();prepare(cfg.backup,cfg.commit)

