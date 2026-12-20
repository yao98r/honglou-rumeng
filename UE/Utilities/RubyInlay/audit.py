"""Read-only inlay check. Compare the bank to an existing pre-inlay revision."""
from pathlib import Path
import json,sys,zlib,struct,hashlib
import numpy as np
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'RubyQin'))
from ruby_qin import parts
src=here.parent/'RubyWorld'/'Source'
def digest(p):
 with p.open('rb')as f:return hashlib.file_digest(f,'sha256').hexdigest()
def read_one(f,i,m):
 uid,flags,mask,n,p,crc=struct.unpack('<6I',f.read(24))
 assert (uid,flags,mask,crc)==(i,m['flags'],m['mask'],m['crc'])
 buf=f.read(p);assert len(buf)==p
 return buf
def audit(backup,staged):
 detail=json.loads((here/'details.json').read_bytes())
 original=json.loads((backup/'world.json').read_bytes())
 updated=json.loads((src/('world.new' if staged else 'world.json')).read_bytes())
 bank=src/('World.revised' if staged else 'World.rbg')
 assert digest(bank)==updated['files']['World.rbg']
 assert digest(backup/'World.rbg')==original['files']['World.rbg']
 expected=dict(original['instances'])
 if 'runtime_lanterns'in updated and 'runtime_lanterns'not in original:
  expected['lantern']+=updated['runtime_lanterns']['instances']
 assert expected==updated['instances']
 delta=set();newf=0;newv=0
 with (backup/'World.rbg').open('rb')as f,bank.open('rb')as g:
  assert f.read(12)==g.read(12)
  for i,(m,n)in enumerate(zip(original['records'],updated['records'],strict=True)):
   assert all(m[k]==n[k]for k in ('asset','key','mask','flags'))
   a=read_one(f,i,m);b=read_one(g,i,n)
   if a==b:continue
   a=zlib.decompress(a);b=zlib.decompress(b)
   if a==b:continue
   assert zlib.crc32(a)==m['crc']and zlib.crc32(b)==n['crc']
   delta.add(str(i));d=detail['assets'][str(i)]
   for A,B in zip(parts(a),parts(b),strict=True):
    mode,v,c,p,u,t,e=A
    typ,w,k,r,o,s,h=B
    assert mode==typ
    if mode:
     assert a[p:e]==b[r:h]
     continue
    assert c<=k and v<=w and d['triangles']==(k-c)//3 and d['vertices']==w-v
    assert a[t:e]==b[s:s+4*c]
    x=np.frombuffer(a,'<f4',14*v,u).reshape(v,14)
    y=np.frombuffer(b,'<f4',14*w,o).reshape(w,14)
    assert np.array_equal(x[:,:9],y[:v,:9]) and np.array_equal(x[:,10:],y[:v,10:])
    assert np.count_nonzero(x[:,9]!=y[:v,9])==d['fabrics_glaze_wood']
    if v==w:continue
    inds=np.frombuffer(b,'<u4',k-c,s+4*c).reshape(-1,3)
    assert inds.min()>=v and inds.max()<w
    assert np.all(np.ptp(y[inds,9],axis=1)<.01)
    assert np.all(np.ptp(y[inds,8],axis=1)<.01)
    newv+=w-v;newf+=(k-c)//3
  assert not f.read(1)and not g.read(1)
 assert set(detail['assets'])==delta
 assert updated['stats']['vertices']-original['stats']['vertices']==newv
 assert updated['stats']['triangles']-original['stats']['triangles']==newf
 print('PASS',len(delta),'of',len(updated['records']),'changed. Original positions, materials, topology, normal vectors, transforms preserved.',newv,'vertices',newf,'triangles added.',updated['files']['World.rbg'])
if __name__=='__main__':audit(Path(sys.argv[1]),'--staged' in sys.argv)

