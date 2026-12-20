"""Generate alpha tracks for the animated, already-directed video takes on the local workstation."""
from castbook import *
import subprocess,numpy as np,cv2,onnxruntime as ort
from functools import lru_cache
from plateset import get
import sys
cv2.setNumThreads(1)
@lru_cache(None)
def get_net():
 f=ROOT/'models/modnet.onnx'
 if sha(f)!='07c308cf0fc7e6e8b2065a12ed7fc07e1de8febb7dc7839d7b7f15dd66584df9':raise RuntimeError('Matte model drifted')
 opt=ort.SessionOptions();opt.intra_op_num_threads=3;opt.inter_op_num_threads=1
 opt.add_session_config_entry('session.intra_op.allow_spinning','0')
 return ort.InferenceSession(str(f),opt,providers=['CPUExecutionProvider'])
def estimate(frame):
 h,w=frame.shape[:2]
 if h!=512:
  frame=cv2.resize(frame,(384,512),interpolation=cv2.INTER_AREA)
 v=np.ascontiguousarray(frame[:,:,::-1].transpose(2,0,1)[None],np.float32)*(1./127.5)-1.
 alpha=get_net().run(['output'],{'input':v})[0][0,0,:,:]
 # Occupied collar and the central facial area always stay completely opaque.
 alpha[55:306,139:245]=1.
 alpha[448:,134:250]=1.
 alpha=np.where(alpha<.017,.0,np.where(alpha>.97,1.,alpha))
 alpha=cv2.GaussianBlur(alpha,(5,5),.78)
 return np.clip(np.rint(alpha*255.),0,255).astype('uint8')
def make_alpha(infile,dest,hz=5):
 t=time.perf_counter()
 vid=cv2.VideoCapture(str(infile))
 fps=float(vid.get(cv2.CAP_PROP_FPS))
 count=int(vid.get(cv2.CAP_PROP_FRAME_COUNT))
 if not vid.isOpened() or count<2 or not 1.<fps<=60.:raise ValueError('Bad take '+str(infile))
 dest.parent.mkdir(exist_ok=True,parents=True)
 v=subprocess.Popen([FF,'-y','-loglevel','error','-nostdin','-f','rawvideo','-pix_fmt','gray','-s','384x512','-r',str(fps),'-i','-','-an','-c:v','ffv1','-threads','2','-level','3','-pix_fmt','gray','-f','matroska',str(dest)],stdin=subprocess.PIPE)
 stride=max(1,round(fps/hz))
 nos=[];n=0;idx=0;former=None;wrote=0;edge0=512
 try:
  while vid.grab():
   if idx%stride==0 or idx==count-1:
    ok,img=vid.retrieve()
    if not ok:raise RuntimeError('incomplete decoder')
    matte=estimate(img)
    nos.append(float(matte.mean()))
    extent=np.where((matte[:,:3].max(1)>112)|(matte[:,-3:].max(1)>112))[0]
    if len(extent):edge0=min(edge0,int(extent[0]))
    if former is not None:
     before,prev=former
     for j in range(prev,idx):
      mix=(j-prev)/(idx-prev)
      layer=cv2.addWeighted(before,1.-mix,matte,mix,0)
      v.stdin.write(layer.tobytes());wrote+=1
    former=(matte,idx)
    n+=1
   idx+=1
  if former:
   v.stdin.write(former[0].tobytes());wrote+=1
 finally:
  vid.release()
  v.stdin.close();rc=v.wait()
 if rc or wrote!=count or idx!=count:raise RuntimeError((rc,idx,count,wrote))
 dt=time.perf_counter()-t
 return dict(edge=edge0,time=round(dt,3),n=n,frames=idx,hz=round(n/dt,2),ava=round(float(np.mean(nos)),1),jump=round(float(np.abs(np.diff(nos)).max()),2))
if __name__=='__main__':
 for name in sys.argv[1:]:
  print(name,make_alpha(ROOT/f'qa/{name}.mp4',ROOT/f'qa/{name}.mkv'),flush=True)

