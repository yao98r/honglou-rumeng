"""Local, deterministic, non-imitative Mandarin performances from pinned, licensed styles."""
from castbook import *
import sys,types,os,re,wave,subprocess
os.environ['HF_HUB_OFFLINE']='1'
os.environ['TOKENIZERS_PARALLELISM']='false'
import numpy as np,torch
from scipy import signal,fft
from scipy.io import wavfile
from functools import lru_cache
RATE=24000
def get(p):return json.loads(p.read_text(encoding='utf8'))
@lru_cache(None)
def reading():return get(KOKORO/'reading.json')
@lru_cache(None)
def engine(device='cuda'):
 pkg=types.ModuleType('kokoro')
 pkg.__path__=[str(ROOT/'lib/kokoro')]
 sys.modules['kokoro']=pkg
 from kokoro.model import KModel
 from loguru import logger
 logger.disable('kokoro')
 torch.set_num_threads(4)
 torch.backends.cuda.matmul.allow_tf32=True
 torch.backends.cudnn.allow_tf32=True
 print('SPEECH',torch.__version__,device,torch.cuda.get_device_name(0) if torch.cuda.is_available()else 'cpu',flush=True)
 m=KModel(repo_id='hexgrad/Kokoro-82M-v1.1-zh',config=str(KOKORO/'config.json'),model=str(KOKORO/'kokoro-v1_1-zh.pth')).eval().to(device)
 return m
def code(k):return k if isinstance(k,str)else f"z{'m' if k<0 else 'f'}_{abs(k):03}"
@lru_cache(None)
def style(k):
 f=KOKORO/'voices'/(code(k)+'.pt')
 return torch.load(str(f),weights_only=True,map_location='cpu')
def pick(v,n):
 return sum(style(k)[min(n,len(style(k)))-1]*w for k,w in v.items())
def signature(v):
 v=sorted((code(k),w,sha(KOKORO/'voices'/(code(k)+'.pt')))for k,w in v.items())
 return hashlib.sha256(json.dumps(v).encode()).hexdigest()
@torch.inference_mode()
def speak(ph,v,speed=1.,device='cuda',seed=11723):
 m=engine(device)
 assert len(ph)<507 and not set(ph)-m.vocab.keys(),(ph,set(ph)-m.vocab.keys())
 torch.manual_seed(seed)
 x=m(ph,pick(v,len(ph)),speed,return_output=True)
 a=x.audio.float().numpy().copy()
 assert np.isfinite(a).all() and len(a)>7000
 d=x.pred_dur.tolist()
 assert len(d)==len(ph)+2
 return a,d
def norm(a):
 a=a-np.mean(a)
 e=float(np.sqrt(np.mean(a*a)))
 if not e>.00005:raise ValueError('silence')
 a*=min(.127/e,.97/max(np.max(np.abs(a)),1e-4)*1.32)
 # Soft peak limiter only above 0.72.
 m=np.abs(a)>.72
 a[m]=np.sign(a[m])*(.72+.254*np.tanh((np.abs(a[m])-.72)/.254))
 a[:144]*=np.linspace(0,1,144)
 a[-144:]*=np.linspace(1,0,144)
 return a
def pcm(a):return np.round(np.clip(a,-1,1)*32765).astype('<i2')
def write(p,a):
 p.parent.mkdir(exist_ok=True,parents=True)
 t=p.with_suffix('.part.wav')
 wavfile.write(t,RATE,pcm(a))
 os.replace(t,p)
def read(p):
 sr,a=wavfile.read(p)
 assert sr==RATE and a.dtype==np.int16 and a.ndim==1
 return a.astype(np.float32)/32768.
def measure(a):
 # 50ms windows, relative energy threshold, normalized positive autocorrelation.
 samples=signal.sosfilt(signal.butter(3,[68,1450],fs=RATE,btype='bandpass',output='sos'),a)[::3]
 w=np.lib.stride_tricks.sliding_window_view(samples,400)[::80]
 energy=np.sum(w*w,axis=1)
 w=w[energy>max(.005,energy.mean()*.105)]
 ffts=fft.rfft(w,800,axis=1)
 ac=fft.irfft(ffts*ffts.conj(),axis=1)[:,:132]
 q=np.hstack((np.zeros((len(w),1)),np.cumsum(w*w,axis=1)))
 ac=ac/np.sqrt(q[:,-1:-133:-1]*(q[:,-1:]-q[:,:132])+1e-9)
 peaks=(ac[:,1:-1]>ac[:,:-2])&(ac[:,1:-1]>=ac[:,2:])
 q=ac[:,1:-1]*peaks
 q[:,:14]=0.
 score=q*(1.-np.arange(130)[None,:]/670.)
 prob=q.max(axis=1)
 lag=score.argmax(axis=1)+1
 f0=8000./lag[prob>.59]
 if len(f0)<10:raise ValueError('F0 missing')
 f0=np.percentile(f0,[15,50,85])
 hi=np.square(np.abs(fft.rfft(a)))[1:]
 cuts=np.linspace(0,12000,len(hi))
 def band(a,b):return hi[(cuts>=a)&(cuts<b)].sum()
 return dict(sec=round(len(a)/RATE,3),f0=[round(v,1)for v in f0],range=round(12*math.log2(f0[2]/f0[0]),2),bright=round(10*math.log10(band(1800,4800)/band(120,1700)+1e-9),2),breath=round(10*math.log10(band(5200,9000)/band(400,3400)+1e-9),2))
def trials():
 t0=time.time()
 print('Preparing 100 comparable readings')
 ph=reading()['P19'][-1]
 notes={}
 for f in sorted((KOKORO/'voices').glob('z*.pt')):
  k=f.stem
  p=KOKORO/'samples'/(k+'.wav')
  if p.exists():a=read(p)
  else:
   a=norm(speak(ph,{k:1})[0])
   write(p,a)
  try:notes[k]=measure(a)
  except Exception as ex:print('BAD',k,ex)
  if len(notes)%10==0:print(k,len(notes),round(time.time()-t0,2),notes.get(k),flush=True)
 save(ROOT/'qa/trials.json',notes)
 print('DONE',len(notes),round(time.time()-t0,2))
if __name__=='__main__':trials()
