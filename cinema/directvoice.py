"""Render alternate performances with the locked storyteller; no pitch shift on a finished file."""
from session import *
from continuity import *
from phrasing import curve
import traceback,sys
from scipy.ndimage import gaussian_filter1d
import shutil
TAKE=ROOT/'dubs'
def getpair(k,path):return path/('C'+k[:3])/(k+'.wav'),path/('C'+k[:3])/(k+'.json')
def original(k):
 w,j=getpair(k,ROOT/'neutral')
 if not w.is_file():w,j=getpair(k,AUDIO)
 m=get(j)
 assert m['actor']==0 and m['unit']==k and m['voice']==bible()[0]['hash'] and not m.get('readingEdition')
 return m,w
def correct(k,m):
 from reciter import read_as
 return read_as(m['spoken'],m['ph'])
def rawspeed(m,v):
 return (1.-min(100,max(0,len(m['ph'])-83))*.00182)*v['rate']/(2**(v['cents']/1200))
def lerp(x,coords):
 idx=torch.tensor(np.clip(coords,0.,x.shape[-1]-1),dtype=torch.float32,device=x.device)
 i=idx.long()
 mult=idx-i
 return x.index_select(-1,i)*(1.-mult)+x.index_select(-1,torch.clamp(i+1,max=x.shape[-1]-1))*mult
@torch.inference_mode()
def directed(k,m,device,strength,tempo=1.):
 mdl=engine(device);v=bible()[0]
 assert m['actor']==0 and v['hash']==m['voice']
 ph=correct(k,m)
 variables={}
 def guide(_,args):
  x,F,N,ref=args
  n=F.shape[-1]
  assert n==x.shape[-1]*2 and abs(m['timeline'][-1]-m['timeline'][0]-n/80.)<.48
  s=curve(k,m,strength,n,N.detach().flatten().cpu().numpy())
  variables.update(s)
  pf=F.detach().flatten().cpu().numpy()
  # Preserve lexical tones. The slow phrase register and dynamic envelope ride over the tonal syllable contours.
  valid=pf>56;levels=np.log2(np.maximum(56.,pf)/117.)*12.
  smooth=lambda v:gaussian_filter1d(v.astype(float),9.,mode='nearest')
  mid=smooth(levels*valid)/np.maximum(smooth(valid),.01)
  expand=np.clip(levels-mid,-5.,5.)*s['wide']
  pitch=np.clip(s['tune']+expand,-3.17,3.53)
  pitch=np.maximum(pitch,np.clip(12.*np.log2(65./np.maximum(pf,61.)),-3.,.15))
  pitch=np.minimum(pitch,np.clip(12.*np.log2(213./np.maximum(pf,60.)),-.48,3.27))
  pitch*=np.clip((pf-34.)/35.,0.,1.)
  variables['tuned']=pitch
  P=F*torch.tensor(np.exp2(pitch/12),device=F.device,dtype=F.dtype)
  guide=1.-np.clip(np.abs(pf-111.)/150.,0.,.95)
  gain=np.clip(.106*s['gain']*guide,-.381,.393)
  energy=N+torch.tensor(gain,device=N.device,dtype=N.dtype)
  z=s['inv']*tempo+(1.-tempo)*np.arange(n)
  timbre=lerp(x,(z.reshape(-1,2).mean(axis=1)-.5)*.5)
  return timbre,lerp(P,z),lerp(energy,z),ref
 hook=mdl.decoder.register_forward_pre_hook(guide)
 try:a,d=speak(ph,v['weights'],rawspeed(m,v),device,token(k+'='+m['spoken']))
 finally:hook.remove()
 unit=2**(v['cents']/1200.)
 if v['cents']:a=signal.resample_poly(a,512,int(round(unit*512))).astype('f4')
 a=signal.sosfilt(signal.butter(2,57,btype='highpass',fs=RATE,output='sos'),a).astype('f4')
 n=len(variables['inv'])
 # Correcting lexical tones can add or remove several decoder frames. Bound the resulting pitch shift.
 left=max(0,int(round(-variables['base']*RATE)));length=round(m['duration']*RATE)
 rawlen=int(round(variables['span']*RATE))
 if abs(rawlen-len(a))>1:
  assert abs(rawlen-len(a))<max(min(RATE*.12,rawlen*.023),min(rawlen*.017,RATE*.20)),(k,len(a),rawlen)
  a=signal.resample(a,rawlen)
 at=(np.arange(len(a))+.5)*n/len(a)-.5
 gain=np.interp(at,variables['warp'][:-1],variables['gain'])
 a=(a*np.power(10.,np.clip(gain*.95,-5.41,4.03)/20.)).astype('f4')
 a=norm(a)
 # Keep quiet passages audibly more intimate after matching per-take peaks.
 a*=min(1.,10.**(float(np.mean(gain))*.77/20.))
 a=a[left:left+length].copy()
 assert len(a)==length,(k,length,len(a))
 a[:160]*=np.linspace(0.,1.,160);a[-220:]*=np.linspace(1.,0.,220)
 q=m.copy();q.update(measure(a))
 ts=(np.array(m['timeline'])-variables['base'])/variables['span']*n
 timemap=variables['warp']*tempo+(1.-tempo)*np.arange(n+1)
 altered=variables['base']+np.interp(ts,np.arange(n+1),timemap)*variables['span']/n
 q['timeline']=np.round(altered,4).tolist()
 q.update(peak=round(float(np.max(np.abs(a))),5),rms=round(float(np.sqrt(np.mean(a*a))),5),
 ph=ph,pcm=hashlib.sha256(pcm(a).tobytes()).hexdigest(),master=m['pcm'],readingEdition=3,
 direction=variables['directions'],strength=strength,tempo=tempo,
 register=[round(float(v),3)for v in np.percentile(variables['tuned'],[3,97])],
 dynamics=[round(float(v),3)for v in np.percentile(gain,[3,97])],maxDelta=round(np.abs(altered-np.array(m['timeline'])).max(),4))
 assert q['voice']==v['hash'] and q['unit']==k and q['duration']==m['duration']
 return a,q

def render(args):
 if args.units=='all':keys=[k for k,r in input_words().items()if r[0]==0 and k[0]!='P']
 else:keys=args.units.split(',')
 print('READING',args.edition,len(keys),args.device,flush=True)
 t0=time.perf_counter();count=0;failures=[]
 folder=TAKE/args.edition
 for key in keys:
  target,report=getpair(key,folder)
  try:
   old,w=original(key)
   if target.is_file()and report.is_file()and not args.redo:
    q=get(report)
    if old['pcm']==q.get('master')and q.get('strength')==args.strength and q.get('tempo')==args.tempo:continue
   a,q=directed(key,old,args.device,args.strength,args.tempo)
   if not(.053<q['rms']<.22 and q['peak']<=.975 and q['maxDelta']<.339):raise ValueError((q['rms'],q['peak'],q['maxDelta']))
   write(target,a)
   assert target.stat().st_size==w.stat().st_size
   save(report,q,None)
   count+=1
   if count<=6 or count%30==0:
    print('READ',count,key,'time',round(time.perf_counter()-t0,2),q['f0'],'old',old['f0'],'sec',q['duration'],'drift',q['maxDelta'],'gain',q['dynamics'],'MB',round(torch.cuda.max_memory_reserved()/1e6),flush=True)
  except Exception as err:
   failures.append((key,str(err)))
   print('BAD',key,str(err),flush=True);traceback.print_exc()
   if len(failures)>=8:break
  if (ROOT/'qa/voice.cut').exists():break
 print('BOOK',args.edition,count,len(failures),'errors',round(time.perf_counter()-t0,1),flush=True)
 save(ROOT/'qa'/('read-'+args.edition+'.json'),failures)
 if failures:raise RuntimeError(failures[:3])
if __name__=='__main__':
 p=argparse.ArgumentParser()
 p.add_argument('--units',default='045-07-N,001-01-N,098-08-F,098-08-N,040-08-F,098-09-F')
 p.add_argument('--edition',default='demo1')
 p.add_argument('--device',default='cuda')
 p.add_argument('--strength',type=float,default=1.);p.add_argument('--tempo',type=float,default=1.)
 p.add_argument('--redo',action='store_true')
 render(p.parse_args())

