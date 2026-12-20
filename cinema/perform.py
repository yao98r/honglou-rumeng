"""Animate only the chosen casting plate directly into movie frames. No meshes or avatar assets."""
from castbook import *
import torch,numpy as np,subprocess,yaml,sys
from src.modules.appearance_feature_extractor import AppearanceFeatureExtractor
from src.modules.motion_extractor import MotionExtractor
from src.modules.warping_network import WarpingNetwork
from src.modules.spade_generator import SPADEDecoder
from src.utils.camera import headpose_pred_to_degree as degrees,get_rotation_matrix as rotate
from collections import OrderedDict
from contextlib import nullcontext
def cam_frame(i):
 from plateset import verify
 h=verify(i)
 f=h['source'];x,y,w,height=h['crop']
 # Fit the 3:4 plate to the camera input without changing aspect ratio.
 args=[FF,'-hide_banner','-loglevel','error','-threads','1','-i',str(f),'-filter_threads','1','-vf',
 f"crop={w}:{height}:{x}:{y}:exact=1,scale=192:256:flags=lanczos,pad=256:256:32:0,fillborders=left=32:right=32:mode=smear,format=rgb24",
 '-f','rawvideo','-vframes','1','pipe:1']
 return np.frombuffer(subprocess.check_output(args),dtype=np.uint8).reshape(256,256,3).copy()
def step(m,raw):
 j=len(raw)
 head=rotate(*[a+raw[:,k]for k,a in enumerate(m['angle'])]).float()
 face=m['expression'].expand(j,-1,-1).clone()
 gape,spread,roundlip,blink,focus_x,focus_y,brow,smile=[raw[:,k] for k in range(3,11)]
 # Controls measured in the native, normalized area of the motion extractor.
 face[:,19,1]+=gape-.002*smile
 face[:,19,2]+=.115*gape
 face[:,17,1]+=.005*smile-.109*gape
 face[:,17,2]-=roundlip*.7-.002*smile
 face[:,20,1]-=spread+.009*smile
 face[:,20,2]-=spread*.78
 face[:,14,1]+=roundlip-spread*.92-.015*smile
 for v in (3,7):
  face[:,v,1]-=.003*smile+.35*roundlip
 for side,upper,lower,bridge in ((-1,11,13,1),(1,15,16,2)):
  face[:,upper,0]+=torch.where(side*focus_x>=0,focus_x,focus_x*.67)
  face[:,upper,1]+=blink-.48*focus_y
  face[:,lower,1]-=blink*.31+focus_y*.17+.002*smile
  face[:,bridge,1]-=side*(brow+.198*blink)
 tr=m['offset']+raw[:,11:14].reshape(-1,1,3)
 return m['scale']*(m['points']@head+face)+tr
def load_net(kind,n,config,device):
 model=kind(**config[n+'_params'])
 w=torch.load(str(ROOT/'models'/(n+'.pth')),map_location='cpu',weights_only=True)
 model.load_state_dict(w,strict=True)
 return model.eval().to(device)
class Studio:
 def __init__(self,device='cuda',batch=4,mixed=True):
  self.device=device;self.batch=batch;self.half=mixed
  self.lru=OrderedDict()
  torch.set_num_threads(3)
  torch.backends.cuda.matmul.allow_tf32=True
  torch.backends.cudnn.allow_tf32=True
  cfg=yaml.safe_load((ROOT/'thirdparty/src/config/models.yaml').read_text(encoding='utf8'))['model_params']
  self.F,self.M,self.W,self.G=[load_net(k,n,cfg,device) for k,n in zip([AppearanceFeatureExtractor,MotionExtractor,WarpingNetwork,SPADEDecoder],['appearance_feature_extractor','motion_extractor','warping_module','spade_generator'])]
 def cast(self,i):
  if i in self.lru:
   self.lru.move_to_end(i)
   return self.lru[i]
  x=torch.tensor(cam_frame(i),device=self.device).float().permute(2,0,1)[None]/255
  d=self.M(x)
  face=self.F(x)
  m=dict(feature=face,points=d['kp'].view(1,21,3),expression=d['exp'].view(1,21,3),scale=d['scale'].reshape(1,1,1),
         offset=d['t'].reshape(1,1,3),angle=[degrees(d[n]).view(-1)for n in ['pitch','yaw','roll']])
  m['offset'][:,:,2]=0
  m['xs']=step(m,torch.zeros((1,14),device=self.device))
  self.lru[i]=m
  if len(self.lru)>10:self.lru.popitem(last=False)
  return m
 @torch.inference_mode()
 def shoot(self,i,controls):
  m=self.cast(i)
  n=len(controls);b=self.batch
  if n<b:controls=np.pad(controls,((0,b-n),(0,0)),mode='edge')
  action=torch.as_tensor(controls,device=self.device,dtype=torch.float32)
  xd=step(m,action)
  with torch.autocast('cuda',dtype=torch.float16) if self.half else nullcontext():
   warped=self.W(m['feature'].expand(b,-1,-1,-1,-1),kp_driving=xd,kp_source=m['xs'].expand(b,-1,-1))
   video=self.G(warped['out'])
  return (video[:n,:,:,64:448].float()*255.+.5).clamp_(0,255).permute(0,2,3,1).contiguous().to(torch.uint8).cpu().numpy()
def pipevideo(path,fps,extra=None,before=None):
 return subprocess.Popen([FF,'-v','error','-nostdin','-y','-f','rawvideo','-pix_fmt','rgb24','-s','384x512','-r',str(fps),'-i','-']+(before or [])+(extra or ['-c:v','libx264','-preset','veryfast','-crf','14','-threads','3','-pix_fmt','yuv420p'])+[str(path)],stdin=subprocess.PIPE)
def test(i,batch):
 t=time.monotonic()
 st=Studio(batch=batch)
 print('LOAD',time.monotonic()-t)
 path=ROOT/'qa'/f'play{i:02}.mp4'
 v=pipevideo(path,12)
 kinds=[(3,.010),(3,.021),(4,.004),(5,.005),(6,.012),(6,.018),(1,6),(0,4),(7,.004),(10,.44)]
 x=np.zeros((len(kinds)*12,14),np.float32)
 for k,(axis,amount) in enumerate(kinds):
  x[12*k:12*k+12,axis]=np.sin(np.linspace(0,np.pi,12))*amount
 t0=time.monotonic()
 for j in range(0,len(x),batch):
  frames=st.shoot(i,x[j:j+batch])
  if j==0:print('INFER',frames.shape,frames.mean(),frames.max(),time.monotonic()-t0)
  v.stdin.write(frames.tobytes())
 v.stdin.close()
 assert v.wait()==0
 print('FILM TEST',path.name,'sec',time.monotonic()-t0,'memory',round(torch.cuda.max_memory_reserved()/1e6))
if __name__=='__main__':test(int(sys.argv[1]),int(sys.argv[2]))

