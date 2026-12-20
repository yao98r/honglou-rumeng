"""Audit masters, exposed labels and caption timing against role assignments after recording."""
from continuity import *
from plateset import verify,serialize
from collections import defaultdict,Counter
import wave,numpy as np
def check():
 by=defaultdict(list)
 failures=[];rms=[];peak=[];outliers=[];total=0;seen=set()
 locked=bible();readings=input_words()
 for i in range(33,len(locked)):
  readings[f'P{i:02}']=next(v for v in readings.values()if v[0]==i)
 assert len(locked)==len(set(v['hash']for v in locked))==len(ALL)
 for i,v in enumerate(locked):
  assert i==v['id']and ALL[i]==v['name']
  if i not in (0,76):verify(i)
  assert v['portrait']==serialize(i)
  assert v['wav_sha256']==sha(file(f'P{i:02}'))
 n=0
 for k,q in readings.items():
  try:
   m=data(k);i=q[0];v=locked[i]
   assert m['actor']==i and m['name']==ALL[i] and m['unit']==k
   assert v['hash']==m['voice']
   assert q[1:]==[m['line'],m['spoken'],m['ph']]
   if k.startswith('P'):assert v['pcm_sha256']==m['pcm']
   else:seen.add(k)
   with wave.open(str(file(k)),'r')as f:
    assert f.getframerate()==24000 and f.getnchannels()==1 and f.getsampwidth()==2
    a=f.readframes(f.getnframes())
   assert hashlib.sha256(a).hexdigest()==m['pcm']
   z=np.frombuffer(a,'<i2').astype(np.float32)/32768.
   assert abs(m['duration']-len(z)/24000.)<1.e-5
   assert m['duration']>.23 and np.isfinite(z).all()
   p=float(np.abs(z).max());l=float(np.sqrt((z*z).mean()))
   assert .005<l<.40 and .02<p<.9999,(k,l,p)
   assert all(b>=a for a,b in zip(m['timeline'],m['timeline'][1:]))
   a=np.flatnonzero(np.abs(z)>.01)
   sec=len(z)/24000.;total+=sec;n+=1
   lead=a[0]/24000.;tail=(len(z)-a[-1])/24000.
   if lead>.45 or tail>.5 or l<.025 or len(m['spoken'])/sec>8.:
    outliers.append((k,round(lead,2),round(tail,2),round(l,2),round(len(m['spoken'])/sec,1)))
   by[i].append((k,sec,m.get('f0',(0,0,0))[1]))
   peak.append(p);rms.append(l)
  except Exception as e:failures.append((k,repr(e)))
 print('MASTER',n,'roles',len(by),'speech',round(total,3),'peaks',round(max(peak),3),'rms',round(min(rms),3),round(max(rms),3),'outliers',len(outliers),'FAIL',len(failures),failures[:3],flush=True)
 reels=json.loads((SRC/'Reels.json').read_text(encoding='utf-8'));cues=0
 for b,i in orders():
  r=reel(b,i)
  try:
   lines,cuts,frames=edit(b,i)
   assert reels[r]==lines and lines
   assert lines[-1][1]<=frames/24.+.0001
   for j,(x,y,s,t)in enumerate(lines):
    assert y>x>=0. and (j==0 or x>=lines[j-1][1]-.0001)
    assert 0<len(t)<=21 and s
   for k in one(b,i):seen.remove(k)
   cues+=len(lines)
  except Exception as e:failures.append((r,repr(e)))
 out=dict(people=len(by),auditions=len(locked),talks=n-len(locked),units=n,cues=cues,reels=len(reels),unassigned=list(seen),seconds=round(total,4),maxPeak=max(peak),minRMS=min(rms),maxRMS=max(rms),review=outliers,failed=failures,by=[dict(i=i,name=ALL[i],lines=len(v)-1,seconds=round(sum(q[1]for q in v),3),pitch=round(float(np.median([q[2]for q in v])),1))for i,v in sorted(by.items())])
 save(ROOT/'qa/listenback.json',out)
 print('CAPTIONS',cues,len(reels),'fail',len(failures),'unassigned',len(seen),failures[:3],flush=True)
 assert not failures and not seen
if __name__=='__main__':check()

