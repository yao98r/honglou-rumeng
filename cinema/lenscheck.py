"""Inspect the actual encoded places and flag short, badly exposed or motionless plates."""
from castbook import *
import sys,cv2,numpy as np,statistics,math
from concurrent.futures import ThreadPoolExecutor
cv2.setNumThreads(1)
def metrics(stem):
 path=SHOTS/(stem+'.mp4')
 vid=cv2.VideoCapture(str(path));fps=vid.get(cv2.CAP_PROP_FPS)
 count=int(vid.get(cv2.CAP_PROP_FRAME_COUNT))
 width=int(vid.get(cv2.CAP_PROP_FRAME_WIDTH));h=int(vid.get(cv2.CAP_PROP_FRAME_HEIGHT))
 if not vid.isOpened()or count!=192 or fps!=24. or width!=1280 or h!=720:
  vid.release()
  return {'id':stem,'problem':'shape or count','frames':count,'fps':fps}
 samples=[]
 for index in [7,103,182]:
  vid.set(cv2.CAP_PROP_POS_FRAMES,index)
  ok,frame=vid.read()
  if not ok:break
  gray=cv2.resize(cv2.cvtColor(frame,cv2.COLOR_BGR2GRAY),(128,72),interpolation=cv2.INTER_AREA)
  samples.append(gray.astype('float32'))
 vid.release()
 if len(samples)!=3:return {'id':stem,'problem':'seek'}
 lo,mid,hi=samples
 cutoff=float(np.mean(np.abs(lo-hi)))
 flat=float(np.mean(np.abs(cv2.Laplacian(mid,cv2.CV_32F))))
 result=dict(id=stem,mean=round(float(mid.mean()),2),sd=round(float(mid.std()),2),bright=round(float((mid>244).mean()),3),dark=round(float((mid<11).mean()),3),change=round(cutoff,3),detail=round(flat,3))
 if cutoff<.25 or mid.std()<7. or mid.mean()<12. or mid.mean()>231. or flat<.52 or result['bright']>.45 or result['dark']>.5:result['problem']='review'
 return result
def go(a,b):
 shots=json.loads((W/'UE/Utilities/RubyFilm/Lenses.json').read_text(encoding='utf8'))['shots']
 targets=[v[0]for v in shots[a:b]]
 print('INSPECT',len(targets),flush=True)
 with ThreadPoolExecutor(max_workers=2) as pool:
  q=[]
  for r in pool.map(metrics,targets):
   q.append(r)
   if len(q)%100==0:print('FRAMES',len(q),'review',sum('problem'in v for v in q),flush=True)
 save(ROOT/'qa'/f'footage-{a}-{b}.json',q)
 review=[v for v in q if 'problem'in v]
 print('INSPECTED',len(q),'FLAGGED',len(review),[v['id']for v in review[:8]],flush=True)
if __name__=='__main__':go(int(sys.argv[1]),int(sys.argv[2]))

