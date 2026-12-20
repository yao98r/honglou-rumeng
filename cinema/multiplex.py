"""Multi-lane actor renderer.
Workers build independent performances and compression contexts. A single GPU
owner multiplexes them without sharing a face, pose, voice or file handle across
lanes. Each output frame has a measured gesture from the 24 Hz performance.
"""
from projector import Projector,torch,np,nn,step
from concurrent import futures
import queue,time,sys,os,hashlib,gc,json,math,argparse,threading
from pathlib import Path
from dailies import filming,target,list_for,ROOT,ALL

class Camera(Projector):
 def __init__(self,batch,variant='record',streams=1):
  super().__init__(device='cuda',batch=batch,mixed=True,variant=variant)
  self.streamCount=streams
  self.decks=[]
  self.issued=0
  self.issuedFrames=0
  self.empty=0
  self.switch=0
  if variant.startswith('mix'):
   from fastscreen import optimize
   optimize(self,variant)
 def players(self,actors):
  # Prepare contiguous copies of the static appearance features once per change of cast.
  people=[self.cast(i) for i in actors]
  params={k:torch.cat([p[k] for p in people],0)for k in ('feature','points','xs','expression','scale','offset')}
  params['angle']=[torch.cat([p['angle'][d]for p in people],0)for d in range(3)]
  return params
 def expose(self,slot,actors,raw):
  stream=slot['run']
  current=torch.cuda.current_stream()
  stream.wait_stream(current)
  with torch.cuda.stream(stream):
   if actors!=slot['cast']:
    self.switch+=1
    params=self.players(actors)
    slot['cast']=actors
    slot['params']=params
    slot['feature'].copy_(params['feature'])
    slot['source'].copy_(params['xs'])
   slot['moves'].copy_(torch.from_numpy(raw),non_blocking=True)
   slot['graph'].replay()
   slot['return'].copy_(slot['frames'],non_blocking=True)
   slot['finished'].record(stream)
  self.issued+=1
 @torch.inference_mode()
 def start(self,actors):
  self.decks=[]
  params=self.players(actors)
  b=self.batch
  assert len(actors)==b and params['points'].shape[0]==b
  for m in range(self.streamCount):
   S=torch.cuda.Stream()
   S.wait_stream(torch.cuda.current_stream())
   with torch.cuda.stream(S), torch.device('cuda'):
    # Persistent action parameters and buffers have stable addresses across replays.
    slot={k:t.clone() for k,t in params.items()if k!='angle'}
    slot['angle']=[a.clone() for a in params['angle']]
    slot['moves']=torch.zeros((b,14),device='cuda')
    slot['run']=S;slot['finished']=torch.cuda.Event()
    slot['cast']=actors; slot['params']=params
    self.source=slot['xs'];self.feature=slot['feature']
    slot['source']=self.source
    for j in range(2):
     self.driver=step(slot,slot['moves'])
     self.core()
   torch.cuda.current_stream().wait_stream(S)
   graph=slot['graph']=torch.cuda.CUDAGraph()
   with torch.cuda.graph(graph,stream=S), torch.device('cuda'):
    self.driver=step(slot,slot['moves'])
    slot['frames']=self.core()
   slot['return']=torch.empty_like(slot['frames'],device='cpu',pin_memory=True)
   self.decks.append(slot)
 @torch.inference_mode()
 def change(self,slot,actors,raw):
  if slot['cast']!=actors:
   params=self.players(actors)
   slot['params']=params
   for k in ('points','expression','scale','offset'):
    slot[k].copy_(params[k])
   for k in range(3):slot['angle'][k].copy_(params['angle'][k])
  self.expose(slot,actors,raw)
 def read(self,slot,copy=True):
  slot['finished'].synchronize()
  a=slot['return'].numpy()
  return a.copy()if copy else a
 @torch.inference_mode()
 def shootFrames(self,actors,controls):
  if not self.decks:self.start(actors)
  slot=self.decks[0]
  self.change(slot,actors,controls)
  return self.read(slot)

class Lane:
 def __init__(self,desk,number,block):
  self.desk=desk;self.index=number;self.batch=block
 def shoot(self,person,cf):
  if self.desk.halt.is_set():raise RuntimeError('Camera unavailable')
  f=futures.Future()
  self.desk.waiting.put((self.index,person,cf,f))
  return f.result(timeout=275.)
class Mixer:
 def __init__(self,cam,lanes,block):
  self.cam=cam
  self.waiting=queue.Queue()
  self.halt=threading.Event()
  self.lanes=[Lane(self,k,block)for k in range(lanes)]
  self.block=block
  self.pending=[None]*lanes
  self.last=[None]*lanes
  self.issued=self.useful=self.uses=self.idles=0
  self.trials=[]
  assert cam.batch%lanes==0 and block>0
  self.grain=cam.batch//lanes
 def put(self,msg):
  j,who,cf,f=msg
  assert self.pending[j]==None and 0<len(cf)<=self.block
  self.pending[j]=[who,cf,0,f,np.empty((len(cf),512,384,3),dtype=np.uint8)]
  self.last[j]=who,cf[-1:]
 def finishDeck(self,slot):
  scraps=slot.pop('render',None)
  if scraps is not None:
   arr=self.cam.read(slot,copy=False)
   for request,s,e,b in scraps:
    request[4][s:e]=arr[b:b+e-s]
    if e==len(request[1]):request[3].set_result(request[4])
 @torch.inference_mode()
 def execute(self,active):
  # Each actor owns one fixed range of channels. A new job can replace
  # that actor immediately after a partial block. No aligned padding is encoded.
  decks=[]
  nlanes=len(self.pending);g=self.grain;B=self.cam.batch
  i=0
  while True:
   if decks:self.finishDeck(decks[i%len(decks)])
   live=sum(1 for h in active if not h.done())
   if live==0:break
   if not any(self.pending):
    if decks:
     for slot in sorted(decks,key=lambda slot:slot.get('serial',-1)):self.finishDeck(slot)
    try:self.put(self.waiting.get(timeout=.06))
    except queue.Empty:continue
   expire=time.perf_counter()+(.151 if i==0 else .009)
   if sum(bool(m) for m in self.pending)<live and decks:
    for slot in sorted(decks,key=lambda slot:slot.get('serial',-1)):self.finishDeck(slot)
   while sum(bool(m) for m in self.pending)<live:
    wait=expire-time.perf_counter()
    try:self.put(self.waiting.get(timeout=max(0.,wait)))
    except queue.Empty:break
   fallback=next(v for v in self.last if v)
   actors=[];chunks=[];raw=np.empty((B,14),np.float32)
   for j,request in enumerate(self.pending):
    b=j*g
    if request is None:
     who,y=self.last[j]or fallback
     actors.extend([who]*g)
     raw[b:b+g]=y
     self.idles+=1
    else:
     who,cf,s,f,data=request
     e=min(s+g,len(cf));request[2]=e
     actors.extend([who]*g)
     raw[b:b+e-s]=cf[s:e]
     if e-s<g:raw[b+e-s:b+g]=cf[e-1]
     chunks.append((request,s,e,b));self.useful+=e-s
     if e==len(cf):self.pending[j]=None
   actors=tuple(actors)
   if not decks:
    self.cam.start(actors)
    decks=self.cam.decks
   slot=decks[i%len(decks)]
   self.cam.change(slot,actors,raw)
   slot['render']=chunks;slot['serial']=i
   self.issued+=B;i+=1
  for slot in sorted(decks,key=lambda slot:slot.get('serial',-1)):self.finishDeck(slot)
 def close(self,exc):
  self.halt.set()
  for request in self.pending:
   if request is not None and not request[3].done():request[3].set_exception(exc)
  for slot in self.cam.decks:
   for request,*_ in slot.get('render',[]):
    if not request[3].done():request[3].set_exception(exc)
  while not self.waiting.empty():self.waiting.get()[3].set_exception(exc)
def suite(args):
 # The fixtures exercise roll, yaw, lip closures, smile and gaze independently.
 def bench(n,c):
  v=np.zeros((n,14),np.float32)
  t=np.arange(n)/n
  v[:,0]=np.linspace(-3.2,4.5,n)*np.cos(t*2.5+c*.6);v[:,1]=2.1*np.cos(t+3.7*c)
  v[:,3]=.014+.013*np.sin(t*21.+.71*c);v[:,4]=.007*np.cos(t*3.2+c*1.7)
  v[:,6]=.014*np.maximum(0,np.cos(c+t*13.))**7;v[:,7]=.003*np.sin(t*9.7+c)
  v[:,10]=.42*np.sin(4.9*t+.3*c)
  return v
 people=(1,5,13,10,7,82)
 count=args.frames
 assert count%2==0 and count%6==0
 controls={k:bench(count//6,k) for k in people}
 def baseline():
  st=Projector(device='cuda',batch=2,mixed=True,variant='plain')
  st.shoot(1,controls[1][:2])
  t=time.perf_counter();out={}
  for who,block in controls.items():
   out[who]=np.concatenate([st.shoot(who,block[i:i+2])for i in range(0,len(block),2)])
  print('REFERENCE',count,'images',round(count/(time.perf_counter()-t),2),'fps',flush=True)
  return out
 @torch.inference_mode()
 def trial(variant,b,lanes,streams):
  cam=Camera(b,variant,streams)
  assert b%lanes==0 and 6%lanes==0
  g=b//lanes
  steps=[]
  for j in range(0,len(people),lanes):
   subset=people[j:j+lanes]
   actors=tuple(x for x in subset for _ in range(g))
   for i in range(0,count//6,g):
    rows=np.concatenate([controls[x][i:i+g]for x in subset])
    assert len(rows)==b
    steps.append((actors,rows,i))
  for who in people:cam.cast(who)
  cam.start(steps[0][0])
  for j in range(2):cam.change(cam.decks[0],*steps[0][:2])
  torch.cuda.synchronize()
  out={x:np.empty_like(v) for x,v in ref.items()}
  def retrieve(slot):
   h=slot.pop('items',None)
   if h is None:return
   actors,i=h
   y=cam.read(slot,copy=False)
   for j in range(lanes):out[actors[j*g]][i:i+g]=y[j*g:(j+1)*g]
  start=time.perf_counter()
  for j,(actors,rows,i)in enumerate(steps):
   slot=cam.decks[j%streams];retrieve(slot)
   cam.change(slot,actors,rows)
   slot['items']=actors,i
  for slot in cam.decks:retrieve(slot)
  torch.cuda.synchronize()
  total=time.perf_counter()-start
  diff=np.concatenate([np.abs(out[x].astype(np.int16)-ref[x]).ravel() for x in people])
  hist=np.bincount(diff,minlength=256).cumsum()
  p999=int(np.searchsorted(hist,.999*hist[-1]))
  peak=round(torch.cuda.max_memory_reserved()/2**20)
  m=dict(kernel=variant,batch=b,lanes=lanes,streams=streams,frames=count,seconds=round(total,3),fps=round(count/total,3),MiB=peak,mean=round(float(diff.mean()),5),p999=p999,max=int(diff.max()))
  m['accepted']=m['mean']<.08 and m['p999']<=2 and m['max']<=10 and peak<5675
  print('LENS',json.dumps(m),flush=True)
  return m
 torch.cuda.set_device(0)
 refFile=ROOT/'qa'/('identity-'+str(count)+'.npz')
 if not refFile.exists():
  ref=baseline()
  np.savez(refFile,**{str(i):x for i,x in ref.items()})
 else:
  with np.load(refFile)as npz:ref={int(i):npz[i] for i in npz.files}
 results=[]
 for key in args.suite.split(','):
  gc.collect();torch.cuda.empty_cache();torch.cuda.reset_peak_memory_stats()
  variant,bs,lanes,streams=key.split(':')
  free,total=torch.cuda.mem_get_info()
  print('TEST',variant,bs,lanes,streams,'free',round(free/2**20),flush=True)
  if free<(1670+580*int(bs)*int(streams))*2**20:print('not enough free memory',flush=True);continue
  try:results.append(trial(variant,int(bs),int(lanes),int(streams)))
  except torch.cuda.OutOfMemoryError:print('OUT OF VRAM',flush=True)
  (ROOT/'qa'/(args.tag+'.json')).write_text(json.dumps(results,indent=1),encoding='utf-8')

def render(a):
 jobs=queue.Queue()
 tasks=list(list_for(a))
 if a.keys:
  keys=a.keys.split(',')
  allow={k:i for i,k in enumerate(keys)}
  tasks=sorted((x for x in tasks if x[0]in allow),key=lambda x:allow[x[0]])
  assert len(tasks)==len(keys)
 for k,m in tasks:jobs.put((k,m))
 print('CAST SESSION',a.kernel,'streams',a.streams,'actors',a.lanes,'batch',a.batch,'shots',len(tasks),'rate',a.rate,flush=True)
 if not tasks:return
 assert len(set(k for k,m in tasks))==len(tasks)
 t=time.perf_counter(); nSkip=nDone=frames=0
 gpu=Camera(a.batch,variant=a.kernel,streams=a.streams)
 mux=Mixer(gpu,a.lanes,a.block)
 protect=threading.Lock()
 done=threading.Event()
 def produce(lane):
  nonlocal nSkip,nDone,frames
  try:
   while not done.is_set()and not (ROOT/'qa/cut.take').exists():
    try:k,m=jobs.get_nowait()
    except queue.Empty:break
    if nDone%8==0:
     import shutil
     if shutil.disk_usage(str(ROOT)).free<8*2**30:raise IOError('Insufficient room for more video')
    ok,f,h=filming(k,m,lane,a.rate,'cuda',a.test)
    with protect:
     if ok:
      nDone+=1;frames+=h['frames']
      elapsed=time.perf_counter()-t
      if nDone<=10 or nDone%5==0 or jobs.empty():print('TAKE',nSkip+nDone,'/',len(tasks),k,h['name'],h['frames'],h['seconds'],'lane',lane.index,'|',round(elapsed,1),'s',round(frames/elapsed,3),'fps',round(torch.cuda.max_memory_reserved()/2**20),'MiB',flush=True)
     else:nSkip+=1
  except BaseException as ex:
   done.set()
   print('FAILED',k,repr(ex),flush=True)
   raise
 with futures.ThreadPoolExecutor(max_workers=a.lanes)as pool:
  active=[pool.submit(produce,lane)for lane in mux.lanes]
  try:mux.execute(active)
  except BaseException as exc:
   done.set();mux.close(exc);raise
  for h in active:h.result()
 assert mux.useful==frames
 elapsed=time.perf_counter()-t
 print('WRAP',nDone,'new',nSkip,'verified',jobs.qsize(),'pending',frames,'frames',round(elapsed,2),'s',round(frames/max(.01,elapsed),2),'fps','fill',round(frames/max(1,mux.issued),4),flush=True)
 if jobs.qsize()and not (ROOT/'qa/cut.take').exists():raise AssertionError('Missing takes')
if __name__=='__main__':
 p=argparse.ArgumentParser()
 p.add_argument('--start',type=int,default=2)
 p.add_argument('--end',type=int,default=121)
 p.add_argument('--rate',type=int,default=24,choices=(24,))
 p.add_argument('--kernel',default='record')
 p.add_argument('--streams',type=int,default=1)
 p.add_argument('--batch',type=int,default=2)
 p.add_argument('--lanes',type=int,default=2)
 p.add_argument('--block',type=int,default=12)
 p.add_argument('--suite');p.add_argument('--tag',default='casting-qa')
 p.add_argument('--frames',type=int,default=72)
 p.add_argument('--slate',action='store_true')
 p.add_argument('--test',action='store_true')
 p.add_argument('--keys')
 a=p.parse_args()
 if a.suite:suite(a)
 else:render(a)

