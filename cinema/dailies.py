"""Render timed performances to H.264. Movie takes carry a voice/face certificate in the QA directory."""
from acting import *
from perform import Studio,pipevideo
import torch,subprocess,os,sys,argparse,concurrent.futures
from plateset import verify,serialize
BUILD=5
ROOTS=ROOT/'takes'
def spot(k):return ROOTS/('Cast'if k[0]=='P'else 'C'+k[:3])/(k+'.mp4')
def pack_code(k,m,v,rate,location,seed):
 q=dict(v=BUILD,k=k,i=m['actor'],pcm=m['pcm'],face=serialize(m['actor']),voice=m['voice'],fps=rate,mood=location,angle=seed)
 return hashlib.sha256(json.dumps(q,sort_keys=True,ensure_ascii=False).encode('utf8')).hexdigest()
def present(k):
 if k[0]=='P':return True
 n,p,t=k.split('-')
 b=next(b for b in BEATS if b['n']==int(n)and b['ordinal']==int(p))
 return speaker(b) not in (0,76) and t=='Q' or t[0]=='P'
def target(k,i):
 if k[0]=='P':return (MOV/'Cast'if i<=17 else ROOT/'out'/'Screen')/(k+'.mp4')
 return spot(k)
def record_for(b):
 tag=f"{b['n']:03}-{b['ordinal']:02}"
 if speaker(b)not in (0,76):
  yield tag+'-Q',b['mood']
 for v in b['roles']:yield tag+f"-P{v['id']:02}",b['mood']
def list_for(args):
 if args.slate:
  for i in range(1,len(ALL)):
   if i==76 or not(args.start<=i<args.end):continue
   yield f'P{i:02}',0
 else:
  for b in BEATS:
   if not args.start<=b['n']<args.end:continue
   yield from record_for(b)
def filming(k,mood,st,rate,device,bench=False):
 w,meta=rec(k)
 i=meta['actor'];p=verify(i)
 assert i not in (0,76)
 slate=k[0]=='P'
 output=target(k,i)
 speech=meta['duration']
 pad=.25 if slate else .16
 frames=math.ceil((speech+2*pad)*rate)
 duration=frames/rate
 angle=0 if slate else (-1. if seed_for(k)%2 else 1.)*(1.75+(i%5)*.56)
 code=pack_code(k,meta,BUILD,rate,mood,angle)
 desc=ROOT/'certificates'/k[:3]/(k+'.json')
 if not bench and output.exists() and desc.exists():
  prior=get(desc)
  if prior['version']==code and prior['bytes']==output.stat().st_size and prior['hash']==sha(output):return False,output,prior
 output.parent.mkdir(parents=True,exist_ok=True)
 path=output.with_suffix('.pending.mp4')
 cf=animate(meta,w,frames,rate,mood,angle,pad,slate)
 before=['-i',str(w)]
 # The same audio master is used for the audition, resampled only for the video stream.
 # Untitled intermediates remain native size. No synthetic sharpen/restore or face swaps.
 extra=['-map','0:v:0','-map','1:a:0','-vf','scale=540:720:flags=spline:out_color_matrix=bt709,format=yuv420p'if slate else 'scale=384:512:flags=bicubic:out_color_matrix=bt709,format=yuv420p',
 '-filter_threads','1','-c:v','libx264','-preset','veryfast','-crf','16'if slate else'12','-threads','3','-pix_fmt','yuv420p','-g',str(rate),'-bf','2','-profile:v','high',
 '-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-af',f'adelay={round(pad*1000)}:all=1,apad,atrim=0:{duration:.6f}',
 '-c:a','aac','-ac','2','-ar','48000','-b:a','160k','-movflags','+faststart','-metadata','title='+k,'-metadata','comment='+code[:24]]
 v=pipevideo(path,rate,extra,before)
 means=[];motion=[];last=None;mouth=[];b=st.batch
 base=time.perf_counter()
 try:
  for j in range(0,frames,b):
   y=st.shoot(i,cf[j:j+b])
   mini=y[:,::8,::8,1].astype(np.float32);means+=mini.mean(axis=(1,2)).round(2).tolist()
   face=y[:,285:374:3,122:262:3,0].astype(np.float32)
   for img in face:
    if last is not None:motion.append(float(np.abs(img-last).mean()))
    mouth.append(float(img[6:20,13:33].mean()))
    last=img
   v.stdin.write(y.tobytes())
 finally:
  v.stdin.close()
  rc=v.wait()
 assert rc==0 and min(means)>16 and max(means)<241 and path.stat().st_size>16384,(k,rc,means[:8])
 assert max(motion)>.30 and np.std(mouth)>.15,(k,'static?')
 if bench:
  staged=ROOT/'qa'/('test_'+k+'.mp4')
  os.replace(path,staged)
  output=staged
 else:os.replace(path,output)
 qual=dict(version=code,unit=k,frames=frames,rate=rate,duration=round(duration,5),head=pad,audio=speech,character=i,name=ALL[i],hash=sha(output),bytes=output.stat().st_size,
           portrait=p['sha256'],panel=p['slot'],voice=meta['voice'],pcm=meta['pcm'],luma=[round(min(means),1),round(max(means),1)],mouth_std=round(float(np.std(mouth)),2),motion=round(float(np.mean(motion)),2),seconds=round(time.perf_counter()-base,2))
 if not bench:save(desc,qual,None)
 return True,output,qual
def shoot(args):
 queue=list(list_for(args))
 if args.keys:queue=[v for v in queue if v[0]in args.keys.split(',')]
 total=len(queue)
 print('STUDIO',total,args.start,args.end,args.batch,args.rate,args.device,flush=True)
 t=time.perf_counter();num=0;count=0;nf=0
 if args.kernel=='plain':
  st=Studio(device=args.device,batch=args.batch,mixed=(args.device=='cuda' and not args.float))
 else:
  assert args.device=='cuda'and not args.float
  from projector import Projector
  st=Projector(device='cuda',batch=args.batch,mixed=True,variant=args.kernel)
 for k,m in queue:
  if (ROOT/'qa/cut.take').exists():print('Cut after take');break
  ok,f,h=filming(k,m,st,args.rate,args.device,args.test)
  count+=1
  if ok:
   nf+=h['frames'];num+=1
   if num<7 or num%10==0 or count==total or args.slate:print('TAKE',count,'/',total,k,h['name'],h['frames'],h['seconds'],h['mouth_std'],'|',round(time.perf_counter()-t,1),'s',round(nf/(time.perf_counter()-t),1),'fps',round(torch.cuda.max_memory_reserved()/1e6),'MB')
 print('SHOT',count,num,nf,round(time.perf_counter()-t,1),round(nf/max(.01,time.perf_counter()-t),1),flush=True)
if __name__=='__main__':
 ap=argparse.ArgumentParser()
 ap.add_argument('--slate',action='store_true');ap.add_argument('--test',action='store_true');ap.add_argument('--float',action='store_true')
 ap.add_argument('--start',type=int,default=1);ap.add_argument('--end',type=int,default=129)
 ap.add_argument('--rate',type=int,default=24);ap.add_argument('--batch',type=int,default=3)
 ap.add_argument('--device',default='cuda');ap.add_argument('--keys');ap.add_argument('--kernel',default='plain')
 shoot(ap.parse_args())

