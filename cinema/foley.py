"""Original sound design, physically-inspired transients, modal resonance and early diffuse reflections."""
from castbook import *
import numpy as np,wave,scipy.signal as sg
SR=44100
BANK=ROOT/'foley';BANK.mkdir(exist_ok=True)
rng=np.random.default_rng(241119)
def noise(t,lo,hi):
 x=sg.sosfilt(sg.butter(3,(lo,hi),fs=SR,btype='bandpass',output='sos'),rng.normal(size=len(t)))
 return x/np.std(x)
def ring(t,on,hz,decay,pitch=1.):
 a=(t-on).clip(0)
 return np.sin(hz*math.tau*(a+pitch*.00072*(1-np.exp(-a*33.))))*np.exp(-decay*a)
def stereo(s):
 result=[]
 for channel in range(2):
  t=np.arange(int(SR*1.3))/SR
  impulse=noise(t,51.,3201.)*np.exp(-t*5.2)*(1.-np.exp(-t*51.))
  impulse*=.045/np.linalg.norm(impulse)
  for ms,g in [(11,.14),(43,.073),(91,.058),(121,.083),(247,.036),(581,.025)]:impulse[int(SR*(ms+rng.uniform(-1.2,2.4))*.001)]+=g
  result.append(s+sg.fftconvolve(s,impulse,'full')[:len(s)])
 return np.column_stack(result)
def save_pcm(path,x,peak=.71):
 x=stereo(x);x*=peak/(np.max(np.abs(x))+.00001)
 t=np.arange(len(x))/SR
 x*=(np.minimum(1.,t*381.)*np.minimum(1.,(t[-1]-t)*2.8))[:,None]
 with wave.open(str(BANK/(path+'.wav')),'wb')as w:
  w.setparams((2,2,SR,len(x),'NONE','raw'))
  w.writeframes(np.round(x*32760.).astype('<i2').tobytes())
 print(path,len(x),round(float(np.std(x)),4))
def thunder():
 t=np.arange(round(SR*4.2))/SR
 air=noise(t,37,111)*(1.58+.37*np.sin(8.*t)+.37*np.sin(15.2*t))*np.exp(-.79*t)
 body=noise(t,43,516)
 snap=noise(t,142,14731)
 for pos,g in ((.035,1.),(.055,.32),(.087,.248),(.135,.168),(.221,.107)):
  a=(t-pos).clip(0)
  air+=g*((3.87*body*np.exp(-a*5.8)+6.1*snap*np.exp(-a*81.)+1.28*ring(t,pos,54.,7.))*(1.-np.exp(-a*2240.)))
 air+=noise(t,52,260)*np.exp(-t*.987)*(1.06+.48*np.sin(6.34*t))
 air+=noise(t,118,1481)*np.exp(-t*2.16)*(.69+.23*np.cos(11.763*t))
 v=noise(t,112,1871)*np.exp(-t*4.45);v*=1.-np.exp(-t*62.)
 air+=sg.fftconvolve(noise(t,57,756)*np.exp(-t*1.97),v)[:len(t)]*.019
 save_pcm('thunder',np.tanh(air*.164))
def crackle():
 t=np.arange(round(SR*20.))/SR
 n=noise(t,66,394)*.56+noise(t,144,1758)*.218+noise(t,2215,12322)*.049
 n*=.68-.19*np.sin(t*1.23)+.11*np.cos(7.43*t)+.16*np.cos(2.01*t)
 for at in rng.uniform(.035,19.9,730):
  j=int(SR*at);z=t[j:j+6100]-t[j]
  x=rng.uniform(468,4122);g=rng.uniform(.06,1.)**3
  n[j:j+len(z)]+=g*(rng.normal(size=len(z))*.61+.54*ring(z,0,x,55.))*np.exp(-z*rng.uniform(39.,641.))*3.
 save_pcm('crackle',np.tanh(n*.48))
def strike():
 t=np.arange(round(SR*3.6))/SR
 x=np.zeros(len(t))
 for h,g,d in ((391.1,.73,1.9),(498.4,.347,1.62),(728.2,.32,2.5),(884.3,.23,2.2),(1170.9,.19,2.94),(1873.,.13,4.8),(2618.,.098,6.)):
  x+=g*(ring(t,0,h,d,1.16)+.406*ring(t,0,h+1.566,d+.1,1.731))
 x+=noise(t,516,9126)*.29*np.exp(-t*51.)
 save_pcm('jade',x,.535)
def cymbal():
 t=np.arange(round(SR*9.2))/SR
 a=np.zeros(len(t))
 for ct,rate in enumerate([.27,.68,1.11,1.37,1.95,2.36,2.77,3.42,4.51,4.85,5.29,5.67,6.17,6.38,7.13,7.77]):
  j=int(rate*SR);z=t[j:j+SR*2]-t[j]
  dt=1 if ct%4 in [0,2] else .65
  hit=ring(z,0.,121,12.4,5.)+.3*ring(z,0.,188.,17.,1.)+noise(z,107,695)*.25*np.exp(-z*21.)
  if ct%4==0:
   for k,h in enumerate([409.,731.,887.,1376.,1775.,2304.,2894.]):hit+=ring(z,0,h,2.9+k*.27,-4.)/(k+1)**.78
  a[j:j+len(z)]+=dt*hit
 a=sg.sosfilt(sg.butter(1,1135,fs=SR,output='sos'),a)
 save_pcm('drums',a,.698)
def save_cues():
 # offsets in film time. A negative offset counts back from the end of the clip.
 fxs={'001-01':[['bell',.12,.28]],'001-02':[['jade',10.2,.18]],'001-03':[['page',.03,.47]],
 '001-06':[['discover',.15,.17],['water',0.,.23]],'001-07':[['discover',.15,.17],['water',0.,.23]],
 '001-09':[['jade',.15,.21]],'001-10':[['thunder',.0,.178]],
 '001-12':[['jade',17.,.126]],'001-13':[['drums',.0,.214]],'001-14':[['crackle',8.1,.115]]}
 extra=ROOT/'foley_extra.json'
 if extra.exists():fxs.update(json.loads(extra.read_text(encoding='utf8')))
 save(BANK/'cues.json',fxs)
if __name__=='__main__':thunder();crackle();strike();cymbal();save_cues()
