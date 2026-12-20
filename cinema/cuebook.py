"""Build a compact, sample-timed index for the film strip. Effects stay on their own fader."""
from continuity import *
from voicebank import groups as speechmarks
import numpy as np, wave, math
from scipy.signal import resample_poly
from functools import lru_cache
from collections import Counter
BANK=ROOT/'foley'
PLAY=SRC/'FilmSound'
@lru_cache(None)
def pcm(name):
 f=BANK/(name+'.wav')
 if not f.is_file():f=UE/'Utilities'/'RubySeason'/'Sources'/(name+'.wav')
 with wave.open(str(f)) as w:
  assert w.getsampwidth()==2
  hz=w.getframerate();channels=w.getnchannels()
  y=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').reshape((-1,channels)).mean(1)/32768.
 div=math.gcd(hz,24000)
 return resample_poly(y,24000//div,hz//div)
def build():
 book=json.loads((ROOT/'edits.json').read_text(encoding='utf8'))
 foley=json.loads((BANK/'cues.json').read_text(encoding='utf8'))
 groups={};seen=set();n=0;size=0;use=Counter()
 PLAY.mkdir(exist_ok=True)
 for b,i in orders():
  rel=reel(b,i);entry=book[rel]
  frames=entry['frames'];length=frames*TICKS
  cues=[]if i else foley.get(key(b),[])
  groups[rel]=[frames,-1,speechmarks(entry)]
  if not cues:continue
  seen.add(key(b))
  track=np.zeros(length,np.float64)
  for name,offset,vol in cues:
   use[name]+=1
   off=int(round(24000.*offset))
   if off<0:off+=length
   assert 0<=off<length,(rel,name,offset,frames)
   sample=pcm(name)[:length-off].copy()
   t=np.arange(len(sample))/24000.
   rise=2. if name in ('water','rain','bamboo','night','wind','birds') else .016
   sample*=np.clip(t/rise,0,1)*np.clip((t[-1]-t)/min(.72,t[-1]*.18),0,1)
   track[off:off+len(sample)]+=sample*vol
  q=np.rint(track*32760.)
  assert 0.<np.abs(q).max()<24500
  q=q.astype('<i2');active=np.flatnonzero(q!=0)
  lo=max(0,int(active[0])-300);hi=min(len(q),int(active[-1])+300)
  assert hi>lo+256
  target=PLAY/(rel.replace('/','-')[:-4]+'.pcm')
  q[lo:hi].tofile(target)
  size+=target.stat().st_size
  groups[rel][1]=lo
  n+=1
 assert set(foley)==seen and len(groups)==len(book)
 save(SRC/'ReelProgram.json',groups,None)
 print('SCORE',len(groups),n,'effects',sum(use.values()),'stems',len(use),'MB',round(size/1e6,3),flush=True)
if __name__=='__main__':build()
