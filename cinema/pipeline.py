"""Conform a finite range of Honglou takes. A producer handle is optional, scoped to that exact process."""
import ctypes,os,shutil,traceback
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
from collections import deque
from filmcut import *

class Producer:
 def __init__(self,pid):
  self.handle=None
  if pid:
   from ctypes import wintypes
   kernel=ctypes.WinDLL('kernel32',use_last_error=True)
   kernel.OpenProcess.argtypes=(wintypes.DWORD,wintypes.BOOL,wintypes.DWORD)
   kernel.OpenProcess.restype=wintypes.HANDLE
   kernel.WaitForSingleObject.argtypes=(wintypes.HANDLE,wintypes.DWORD)
   kernel.WaitForSingleObject.restype=wintypes.DWORD
   kernel.CloseHandle.argtypes=(wintypes.HANDLE,)
   self.kernel=kernel
   self.handle=kernel.OpenProcess(0x00100000,False,pid)
   if not self.handle:raise ctypes.WinError(ctypes.get_last_error())
 def alive(self):
  return self.handle is not None and self.kernel.WaitForSingleObject(self.handle,0)==258
 def close(self):
  if self.handle is not None:self.kernel.CloseHandle(self.handle);self.handle=None

def ready(b,i):
 # Files are published by rename, certificate last.
 for unit,normal in zip(one(b,i),choose(b,i)):
  actor=i or (speaker(b) if unit.endswith('-Q') else 0)
  if performance(unit,actor)and not (ROOT/'certificates'/unit[:3]/(unit+'.json')).exists():return False
  if not shotPath(b,i,unit.split('-')[-1],normal).exists():return False
 return True

def run(a):
 producer=Producer(a.producer)
 jobs=deque();queue={};todo=deque()
 skip=made=feats=0
 stop=SH/'filmcut.stop'
 for b,i in orders():
  if not a.first<=b['n']<a.end:continue
  if a.part=='actors'and not i and speaker(b)in(0,76):continue
  if a.part=='plain'and (i or speaker(b)not in(0,76)):continue
  k=reel(b,i)
  if a.only and k[:-4]not in a.only.split(','):continue
  if ready(b,i):jobs.append((b,i))
  else:todo.append((b,i))
 total=len(jobs)+len(todo)
 print('CONFORM',a.first,a.end,a.part,a.producer,'all',total,'ready',len(jobs),'deferred',len(todo),flush=True)
 t=time.perf_counter();last=t;since=t;bytes_out=0;defer=0
 errors=[]
 try:
  with ThreadPoolExecutor(max_workers=a.jobs)as pool:
   while queue or jobs or todo:
    now=time.perf_counter()
    alive=producer.alive()
    if stop.exists():print('Paused at requested boundary');break
    if shutil.disk_usage(str(MOV)).free < 9*1024**3:raise OSError('Reserve for game files reached')
    while len(queue)<a.jobs:
     if not jobs and todo:
      b,i=todo[0]
      if ready(b,i):
       jobs.append(todo.popleft())
      elif not alive:
       # The producer exited. Check all others once, report anything missing, then finish.
       for b,i in todo:
        if ready(b,i):jobs.append((b,i))
        else:
         defer+=1
         if defer<4:print('NOT READY',reel(b,i),needs(b,i))
       todo.clear()
      elif now-last>=65:
       # Some inserts are directed out of order.
       q=deque()
       for b,i in todo:
        if ready(b,i):jobs.append((b,i))
        else:q.append((b,i))
       todo=q;last=now
     if not jobs:break
     b,i=jobs.popleft()
     queue[pool.submit(compile_clip,b,i,a)]=(b,i)
    if not queue:
     if todo and producer.alive():time.sleep(1.1)
     continue
    finished,_=wait(queue,return_when=FIRST_COMPLETED,timeout=55)
    for f in finished:
     b,i=queue.pop(f)
     try:
      rec,new=f.result()
      if not rec:raise RuntimeError('Inputs changed mid-job: '+repr(needs(b,i)))
      if new:
       made+=1;feats+=rec['frames'];bytes_out+=rec['bytes']
       if made<=8 or made%5==0 or now-since>115:
        print('EDIT',made+skip,'/',total,rec['key'],rec['elapsed'],'s | new',made,round(feats/1440.,1),'min',round(bytes_out/1e9,2),'GB elapsed',round(time.perf_counter()-t,1),'s',flush=True);since=now
      else:skip+=1
     except Exception as ex:
      print('FAIL',reel(b,i),str(ex)[:280],flush=True)
      traceback.print_exc()
      errors.append(reel(b,i))
      if len(errors)>3:raise
 finally:
  producer.close()
  print('END',total,'created',made,'reused',skip,'deferred',defer+len(jobs)+len(todo),'failed',errors,round(time.perf_counter()-t,2),'sec',flush=True)
 if errors or (a.require and made+skip!=total):raise SystemExit(2)
if __name__=='__main__':
 ap=argparse.ArgumentParser()
 ap.add_argument('--first',type=int,default=1);ap.add_argument('--end',type=int,default=121)
 ap.add_argument('--threads',type=int,default=4);ap.add_argument('--jobs',type=int,default=1)
 ap.add_argument('--producer',type=int,default=0);ap.add_argument('--part',choices=['actors','plain','both'],default='actors')
 ap.add_argument('--preset',default='fast');ap.add_argument('--hz',type=float,default=4.);ap.add_argument('--crf',type=int,default=20)
 ap.add_argument('--only',default='');ap.add_argument('--force',action='store_true')
 ap.add_argument('--require',action='store_true')
 ap.set_defaults(pretest=False,check=True)
 args=ap.parse_args()
 assert 1<=args.jobs<=3 and 1<=args.threads<=8
 run(args)
