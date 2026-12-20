"""Independent vision, timing and sound QC. Decode *all* frames and compare each AAC cue with its approved PCM."""
from filmcut import *
import re,os,sys,time,tempfile
from collections import Counter
VERSION=3
FOLDER=ROOT/'inspection'
def demand(x,*args):
 if not x:raise ValueError(' '.join(map(str,args)))
@lru_cache(None)
def reelinfo():return get(SRC/'Reels.json')
def cast(i):
 u=f'P{i:02d}'
 src=(MOV/'Cast' if i<=17 else ROOT/'out'/'Screen')/(u+'.mp4')
 c=get(ROOT/'certificates'/u[:3]/(u+'.json'))
 d=data(u);im=bible()[i]['portrait']
 demand(d['actor']==i and d['voice']==bible()[i]['hash']==c['voice'] and c['portrait']==im['sha256'] and c['panel']==im['slot'] and c['pcm']==d['pcm'],'Cast change',u)
 demand(c['mouth_std']>.14 and c['motion']>0,'No activity',u)
 return src,c['frames'],[(u,6)],[i],c['hash']
def scene(b,i):
 name=reel(b,i);rec=get(note(b,i))
 lines,cuts,frames=edit(b,i)
 demand(lines==reelinfo()[name] and len(lines)==rec['cues'] and rec['frames']==frames,'Caption/duration mismatch')
 demand(len(cuts)==len(rec['parts']),'Segment count')
 demand(proof(b,i)==rec['inputs'],'Source changed',name)
 ids=[]
 for v,q in zip(cuts,rec['parts']):
  k=v['k'];m=v['m']
  demand(k==q['segment'] and m['pcm']==q['pcm'] and m['actor']==q['actor'] and m['voice']==q['voice'] and v['s']==q['at'],'Track mismatch',k)
  if performance(k,m['actor']):
   c=cert(k,m)
   demand(q['performance']==c['hash']==fingerprint(take(k)) and q['face']==c['portrait'] and q['panel']==c['panel'] and c['rate']==24,'Performance invalid',k)
  else:demand('performance'not in q,'Unexpected human',k)
  ids.append(m['actor'])
 return realfile(b,i),frames,[(v['k'],v['s']) for v in cuts],ids,rec['hash']
def similarity(pcm,lines):
 scores=[]
 for k,n in lines:
  src=file(k)
  raw=baseline(src,src.stat().st_mtime_ns)
  demand(hashlib.sha256(raw).hexdigest()==data(k)['pcm'],'Master changed',k)
  expected=np.frombuffer(raw,dtype='<i2').astype(np.float64)
  actual=pcm[n*1000:n*1000+len(expected)].astype(np.float64)
  demand(actual.size==expected.size,'Voice too short',k)
  norm=np.linalg.norm(expected)*np.linalg.norm(actual)
  val=float(np.dot(actual,expected)/max(1.,norm))
  demand(val>.93,'AAC drift',k,round(val,4))
  scores.append(round(val,6))
 return scores
def inspect(src,frames,lines,actors,sha0,screen=False,again=False):
 stamp=FOLDER/(('Cast'if screen else src.parent.name)+'/'+src.stem+'.json')
 tag=sha(src)
 demand(sha0==tag,'File integrity',src.name)
 if stamp.exists() and not again:
  old=get(stamp)
  if old['hash']==tag and old.get('v')==VERSION:return old,False
 width=96 if screen else 128
 height=128 if screen else 72
 tmp=ROOT/'scratch';tmp.mkdir(exist_ok=True)
 with tempfile.TemporaryDirectory(dir=tmp,prefix='projection-') as directory:
  p=Path(directory)
  cmd=[FF,'-nostdin','-hide_banner','-v','info','-nostats','-xerror','-filter_threads','1','-threads','2','-i',str(src),
   '-map','0:v:0','-an','-vf',f'scale={width}:{height}:flags=area,format=gray,showinfo=checksum=0','-threads','1','-fps_mode','passthrough','-f','rawvideo',str(p/'frames.bin'),
   '-map','0:a:0','-vn','-ac','1','-ar','24000','-acodec','pcm_s16le','-f','s16le',str(p/'track.bin')]
  rc=subprocess.run(cmd,capture_output=True,timeout=160)
  text=rc.stderr.decode('utf8',errors='replace')
  if rc.returncode:raise RuntimeError('H264 read '+text[-500:])
  meta=text.split('Stream mapping:')[0]
  demand(('540x720' if screen else '1280x720')in meta and '24 fps'in meta and 'Video: h264'in meta and 'yuv420p'in meta,'Unsupported format',meta[-440:])
  demand('Audio: aac'in meta and '48000 Hz, stereo'in meta,'Audio format',meta[-195:])
  pts=np.fromiter((int(m[1])for m in re.finditer(r'\bn:\s*\d+\s+pts:\s*(-?\d+)',text)),dtype=np.int64)
  demand(len(pts)==frames and pts[0]==0 and pts[1]>0 and np.all(np.diff(pts)==pts[1]),'PTS discontinuity',len(pts),frames,pts[:3],pts[-3:])
  buf=np.fromfile(p/'frames.bin',dtype=np.uint8)
  pcm=np.fromfile(p/'track.bin',dtype='<i2')
 demand(buf.size==frames*width*height,'Frame count',buf.size,frames)
 remainder=int(len(pcm)-frames*TICKS)
 demand(-2<=remainder<=513,'Audio duration mismatch',remainder)
 score=similarity(pcm,lines)
 pixels=buf.reshape((-1,height,width))[:,0 if screen else 5:height if screen else height-5,:]
 lum=pixels.mean((1,2))
 active=lum if screen else lum[7:-7]
 demand(active.min()>2.8 and active.max()<253,'Black/white frame',active.min(),active.max())
 steps=np.abs(np.diff(pixels.astype(np.int16),axis=0)).mean((1,2))
 changes=np.flatnonzero(steps>.052)
 hold=int(np.diff(np.r_[0,changes,len(steps)]).max())
 flags=[]
 if hold>=24:flags.append('long-still')
 if active.min()<11:flags.append('dark')
 if active.max()>231:flags.append('pale')
 if np.mean(steps)<.12:flags.append('subtle')
 report=dict(v=VERSION,file=('Cast/' if screen else src.parent.name+'/')+src.name,hash=tag,bytes=src.stat().st_size,
    frames=frames,lines=[k for k,n in lines],actors=actors,correlation=score,tail=remainder,flags=flags,hold=hold,
    luma=[round(float(active.min()),2),round(float(active.max()),2)],motion=round(float(np.mean(steps)),3))
 save(stamp,report,None)
 return report,True
def main():
 ap=argparse.ArgumentParser()
 ap.add_argument('--part',choices=['cast','film','all'],default='all')
 ap.add_argument('--first',type=int,default=1);ap.add_argument('--end',type=int,default=121)
 ap.add_argument('--only',default='');ap.add_argument('--tag',default='projection');ap.add_argument('--again',action='store_true');ap.add_argument('--require',action='store_true')
 a=ap.parse_args()
 results=[];errors=[];new=0;missing=[];focus=set(a.only.split(',')) if a.only else set();t0=time.perf_counter()
 todo=[]
 if a.part!='film':
  for i in range(1,len(ALL)):
   if i!=76:todo.append((f'Cast/P{i:02}',None,i))
 if a.part!='cast':
  for b,i in orders():
   if a.first<=b['n']<a.end:todo.append((reel(b,i)[:-4],b,i))
 for name,b,i in todo:
  if focus and name not in focus:continue
  if not b and not (ROOT/'certificates'/name[5:8]/(name[5:]+'.json')).exists() or b and not note(b,i).exists():missing.append(name);continue
  try:
   info=scene(b,i) if b else cast(i)
   record,made=inspect(*info,screen=not b,again=a.again)
   results.append(record);new+=made
   if made and (new<=5 or new%25==0):print('SCAN',len(results),'new',new,name,record['frames'],min(record['correlation']),record['luma'],record['hold'],round(time.perf_counter()-t0,1),flush=True)
  except Exception as e:
   print('INVALID',name,str(e)[:179],flush=True)
   errors.append((name,str(e)[:290]))
   if len(errors)<3:traceback.print_exc()
   if len(errors)>=10:break
  if (SH/'inspection.stop').exists():raise RuntimeError('stopped at requested boundary')
 metrics=dict(files=len(results),frames=sum(x['frames']for x in results),speech=sum(len(x['lines'])for x in results),
   bytes=sum(x['bytes']for x in results),worst=min((min(x['correlation'])for x in results),default=-1),minY=min((x['luma'][0]for x in results),default=-1),maxY=max((x['luma'][1]for x in results),default=-1),
   maxHold=max((x['hold']for x in results),default=-1),flags=dict(Counter(s for x in results for s in x['flags'])))
 save(SH/(a.tag+'.json'),dict(metrics=metrics,errors=errors,missing=missing,review=[x['file'] for x in results if x['flags']],total=len(todo),version=VERSION))
 print('METRICS',metrics)
 print('PROJECTION',len(results),'new',new,'omitted',len(missing),'errors',len(errors),'elapsed',round(time.perf_counter()-t0,2))
 if errors or (a.require and missing):raise SystemExit(3)
if __name__=='__main__':main()
