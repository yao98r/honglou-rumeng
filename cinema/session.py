"""Record and audit all lines. PCM masters and compact timing sidecars are independent of the game."""
from throat import *
from collections import Counter
import argparse
def name_key(b):return f"{b['n']:03}-{b['ordinal']:02}"
def keys():
 for i in range(len(NAMES)):yield f'P{i:02}'
 for b in BEATS:
  s=name_key(b)
  yield s+'-N'
  yield s+'-Q'
  for v in b['roles']:yield s+f"-P{v['id']:02}"
  yield s+'-F'
def paths(k,folder=AUDIO):
 d=folder/('Cast' if k[0]=='P' else 'C'+k[:3])
 return d/(k+'.wav'),d/(k+'.json')
def token(k):
 return int.from_bytes(hashlib.sha256(k.encode('utf8')).digest()[:4],'little')
def entry(k,v,p):
 return hashlib.sha256(json.dumps([2,k,v,p],ensure_ascii=False,sort_keys=True).encode('utf8')).hexdigest()
def voiced(k,v,p,device):
 i,s,text,ph=p
 assert i==v['id'] and ALL[i]==v['name']
 cents=v['cents']
 shift=2**(cents/1200)
 timing=v['rate']
 n=len(ph)
 # Correct the long-sentence acceleration of the Mandarin model, not the character's cadence.
 speed=(1.-min(100,max(0,n-83))*.00182)*timing/shift
 assert .60<speed<1.25
 a,ds=speak(ph,v['weights'],speed,device,token(k+'='+text))
 # Apply a per-performer constant pitch offset while compensating for rate at synthesis.
 if cents:
  step=int(round(shift*512))
  a=signal.resample_poly(a,512,step).astype(np.float32)
 a=signal.sosfilt(signal.butter(2,57,btype='highpass',fs=RATE,output='sos'),a).astype(np.float32)
 a=norm(a)
 d=len(a)/RATE
 hop=120
 amp=np.sqrt(np.mean(a[:len(a)//hop*hop].reshape(-1,hop)**2,axis=1))
 high=np.nonzero(amp>.004)[0]
 assert len(high)>14 and amp.max()>.045
 # Retain an audible breath at the head and tail and cut only excessive silence.
 lcut=max(0,(high[0]-27)*hop);rcut=min(len(a),(high[-1]+35)*hop)
 before=lcut/RATE;after=(len(a)-rcut)/RATE
 a=a[lcut:rcut].copy()
 a[:100]*=np.linspace(0,1,100)
 a[-170:]*=np.linspace(1,0,170)
 m=measure(a)if len(a)>RATE*1.3 else {'sec':round(len(a)/RATE,3)}
 m['peak']=round(float(np.max(np.abs(a))),4)
 m['rms']=round(float(np.sqrt(np.mean(a*a))),4)
 m['duration']=round(len(a)/RATE,6)
 m['rate']=round(speed,5);m['spoken']=text
 m['timeline']=[round(float(t),4)for t in np.cumsum([0]+ds)*d/sum(ds)-before]
 m['ph']=ph
 m['actor']=v['id'];m['name']=v['name'];m['voice']=v['hash'];m['read']=entry(k,v,p)
 m['line']=s
 m['cut']=[round(float(before),3),round(float(after),3)]
 m['unit']=k
 m['pcm']=hashlib.sha256(pcm(a).tobytes()).hexdigest()
 return a,m
def record(k,v,p,folder,device):
 w,j=paths(k,folder)
 if w.exists()and j.exists():
  data=get(j)
  if data['read']==entry(k,v,p)and abs(w.stat().st_size-44-RATE*2*data['duration'])<2:return data,False
 a,data=voiced(k,v,p,device)
 write(w,a)
 save(j,data,indent=None)
 return data,True
def encode(args):
 db=reading()
 vs=get(ROOT/args.cast)
 assert all(v['id']==i and v['name']==ALL[i]for i,v in enumerate(vs))
 folder=ROOT/args.folder
 if args.reps:
  for i in range(33,len(vs)):
   k,p=next((k,p)for k,p in db.items()if p[0]==i)
   db[f'P{i:02}']=p
  todo=[f'P{i:02}'for i in range(len(vs))]
 else:todo=list(keys())
 if args.only:todo=[k for k in todo if re.fullmatch(args.only,k)]
 if args.start:todo=todo[args.start:]
 if args.max:todo=todo[:args.max]
 print('Recording',len(todo),'cues',folder,flush=True)
 since=time.perf_counter()
 done=0;new=0;seconds=0.;errs=[]
 for k in todo:
  p=db[k];v=vs[p[0]]
  try:
   x,again=record(k,v,p,folder,args.device)
  except KeyboardInterrupt:raise
  except Exception as e:
   if not done or isinstance(e,torch.cuda.OutOfMemoryError):raise
   errs.append([k,repr(e)])
   print('ISSUE',k,str(e),flush=True)
   if len(errs)>=12:raise
   continue
  seconds+=x['duration'];done+=1;new+=int(again)
  if done<=4 or done%50==0:print('REC',done,new,k,x['name'],round(x['duration'],2),x.get('f0'),round(seconds,1),'s audio;',round(time.perf_counter()-since,1),'s elapsed',round(torch.cuda.max_memory_reserved()/1e6),'MB',flush=True)
  if (ROOT/'qa'/'session.stop').exists():
   print('break requested');break
 print('RECORDED',done,new,round(seconds,1),'elapsed',round(time.perf_counter()-since,1),'errors',len(errs))
 save(ROOT/f'qa/failed_{args.label}.json',errs)
if __name__=='__main__':
 ap=argparse.ArgumentParser()
 ap.add_argument('--cast',default='identity.json')
 ap.add_argument('--folder',default='audio')
 ap.add_argument('--label',default='main')
 ap.add_argument('--start',type=int,default=0)
 ap.add_argument('--max',type=int,default=0)
 ap.add_argument('--only',default='')
 ap.add_argument('--device',default='cuda')
 ap.add_argument('--reps',action='store_true')
 encode(ap.parse_args())

