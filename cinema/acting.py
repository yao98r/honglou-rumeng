"""Phoneme timing, glances and emotion cues for the offline film camera. No face assets generated."""
from castbook import *
import numpy as np,wave
from scipy.ndimage import gaussian_filter1d
from scipy.signal import find_peaks
from math import pi
from plateset import get
def rec(k):
 stem=AUDIO/('Cast' if k.startswith('P') else 'C'+k[:3])/k
 return stem.with_suffix('.wav'),get(stem.with_suffix('.json'))
def sound(w):
 with wave.open(str(w))as f:
  assert f.getframerate()==24000 and f.getsampwidth()==2 and f.getnchannels()==1
  return np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(np.float32)/32768.
def seed_for(s):return int.from_bytes(hashlib.sha256(s.encode()).digest()[:4],'big')
def level(a,t):
 size=120
 z=a[:len(a)//size*size].reshape(-1,size)
 e=np.sqrt(np.mean(z*z,axis=1))
 e=gaussian_filter1d(e,2.5,mode='constant')
 j=np.arange(len(z))*.005+.0025
 return np.interp(t,j,np.sqrt(np.clip((e-.003)/max(.07,np.percentile(e,88)),0,1.32)),left=0,right=0)
def smooth(x):return np.clip(x,0,1)**2*(3-2*np.clip(x,0,1))
def animate(meta,w,frames,rate,mood=0,angle=0.,hold=0.,slate=False):
 # Trajectories are sampled at 200 Hz from real synthesized syllable lengths, then filtered
 # before exposure at the movie frame rate. No face tracking or biometric input of any kind.
 times=(np.arange(frames)+.5)/rate-hold
 dur=meta['duration']
 seed=seed_for(meta['unit']+meta['pcm'][:9])
 rng=np.random.default_rng(seed)
 i=meta['actor']
 t=np.arange(-.8,dur+.9,.005)
 e=level(sound(w),t+.028)
 pho='^'+meta['ph']+'$';u=np.array(meta['timeline'])
 assert len(pho)+1==len(u)
 ids=np.clip(np.searchsorted(u,t+.068,side='right')-1,0,len(pho)-1)
 shapes=np.zeros((len(pho),3))
 last=(0,0,0)
 lips=[]
 for j,c in enumerate(pho):
  start,end=u[j:j+2]
  if c in 'ㄅㄆㄇ':
   last=(-.035,0,0)
   lips.append((start,end))
  elif c in 'ㄚㄞㄠㄢㄤ压言阳要穵外万王':last=(1.,.12,0)
  elif c in 'ㄜㄦㄣㄥ':last=(.73,.12,0)
  elif c in 'ㄧㄟ阴应ㄝ':last=(.44,1.,0)
  elif c in 'ㄨㄩ云文用中为瓮':last=(.37,-.15,1.)
  elif c in 'ㄡㄛ我又月元':last=(.73,-.14,.77)
  elif c in 'ㄉㄊㄋㄌㄍㄎㄏㄐㄑㄒ':last=(.45,.28,0)
  elif c in 'ㄓㄔㄕㄗㄘㄙㄖㄭ十':last=(.31,.29,.14)
  elif c=='ㄈ':last=(.20,.20,.12)
  elif c in '12345R':pass
  elif c=='/'and end-start<.10:last=(last[0]*.63,last[1]*.67,last[2]*.69)
  else:last=(0,0,0)
  shapes[j]=last
 x=gaussian_filter1d(shapes[ids],4.4,axis=0,mode='nearest')
 open_lip=(.023*x[:,0]+.0026)*np.power(e,.67)
 for a,b in lips:
  c=a+.26*(b-a)-.048
  open_lip*=1-.965*np.exp(-((t-c)/(.024+min(.026,(b-a)/3)))**2)
 spread=x[:,1]*e*.0049
 rounded=x[:,2]*e*.0055
 # In the smiles of these plates the original lips are already slightly parted.
 if i in (5,9,13,17,20,29,50):open_lip*=.84
 if i in (19,24,25,26,27,45,78,80):open_lip*=1.13
 speech=gaussian_filter1d(e,14)
 cues=np.zeros((len(t),14),np.float32)
 cues[:,3]=gaussian_filter1d(open_lip,1.9)
 cues[:,4]=spread;cues[:,5]=rounded
 vigorous=i in (4,5,9,14,20,23,37,44,54,55,64,107)
 calm=i in (1,6,7,11,12,18,19,22,24,26,30,32,47,65,120)
 tempo=1.18 if vigorous else .81 if calm else 1.
 if slate:mood=1 if i in (5,10,13,16,17,20,31)else 0
 # Mood is scene-specific and never changes the voice preset or casting image.
 smile=[.045,.197,.027,-.074,-.116,.018,-.109,-.012][mood]
 brow=[.0001,.00085,.00068,-.00198,-.00107,.00013,-.00082,.00075][mood]
 if not slate and any(c in meta['line']for c in '淚哭喪死痛悔亡恨'):
  smile=min(smile,-.101);brow=min(brow,-.00083)
 if not slate and i in (5,9,13,16,17,20,50)and smile<.03:smile-=.16
 phase=rng.uniform(-pi,pi,5)
 def breath(period,j):return np.sin(2*pi*t/period+phase[j])
 fade=smooth((t+hold)/.29)*smooth((dur+hold-t)/.34)
 if not slate:fade=.29+.71*fade
 beats=np.zeros_like(t)
 starts,_=find_peaks(speech,height=.45,distance=int(120/tempo),prominence=.23)
 for index in starts:
  amp=rng.uniform(.4,1.32)
  center=t[index]
  beats+=amp*np.exp(-((t-center+.05)/.145)**2)-.46*amp*np.exp(-((t-center-.145)/.202)**2)
 # Gentle eye saccades lead the head. Keep every blink in a physically short interval.
 fx=0;fy=0;vx=np.zeros_like(t);vy=np.zeros_like(t);look=np.zeros_like(t)
 n=.39*rng.uniform(.57,1.3)
 while n<dur-.22:
  p=rng.uniform(-.0027,.0027)
  q=rng.uniform(-.0022,.0017)
  if mood in (3,4,6):q-=.001
  if n>dur-.99:p=q=0
  vx+=(p-fx)*smooth((t-n+.1)/.102);vy+=(q-fy)*smooth((t-n+.1)/.11)
  look+=(p-fx)*smooth((t-n-.075)/.63)
  fx=p;fy=q;n+=rng.uniform(1.05,2.34)/tempo
 start=rng.uniform(.89,2.92)
 while start<dur-.18:
  near=np.flatnonzero((t>start-.35)&(t<start+.35))
  if near.size:
   mid=t[near[np.argmin(speech[near])]]
   if mid<dur-.14:
    blink=.0188*smooth((t-mid+.075)/.070)*(1-smooth((t-mid-.015)/.108))
    cues[:,6]+=blink
    cues[:,0]+=blink*21
  start+=rng.uniform(2.36,4.99)/tempo
 turn=smooth((t+.1)/.63)*(1-smooth((t-dur+.78)/.81))
 cues[:,0]+=1.09*breath(3.6,2)+tempo*1.05*beats-.46*speech-.35*cues[:,3]*25
 cues[:,1]=angle*turn+look*463+1.95*breath(5.7,1)+.46*breath(2.64,0)
 cues[:,2]=.66*breath(4.45,3)+.17*beats+.19*breath(1.9,2)
 cues[:,7]=vx-.00027*cues[:,1];cues[:,8]=vy
 cues[:,9]=brow+tempo*.00143*beats+.00038*breath(3.81,2)
 cues[:,10]=smile*(.64+.36*speech)+.038*breath(4.89,0)-.032*beats
 cues[:,11]=.0019*breath(5.82,4)+.00055*cues[:,1];cues[:,12]=.00268*breath(3.82,2)+.001*beats
 cues[:,[0,1,2,7,8,9,10,11,12]]*=fade[:,None]
 if not slate and mood in (4,6):cues[:,0]+=1.8*fade
 for j in [3,4,5]:cues[:,j]=gaussian_filter1d(cues[:,j],.23/(.005*rate))
 # Render exposure-averaged movement rather than aliasing one instantaneous sample.
 return np.column_stack([np.interp(times,t,x)for x in cues.T]).astype('float32')
def first(k):
 w,m=rec(k)
 ct=animate(m,w,math.ceil(m['duration']*24),24)
 print(k,m['name'],ct.shape,ct.max(axis=0).round(4).tolist(),np.isfinite(ct).all())
if __name__=='__main__':
 for k in ('P01','P05','P18','001-01-Q','001-07-Q'):first(k)

