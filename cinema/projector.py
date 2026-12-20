"""Hot path for the locked, mixed-precision, offline performer renderer.
Do not change learned parameters. Align 3D feature channels and reuse a capture
on a single device. Inputs are still computed by perform.step for each pose."""
from perform import Studio,step,torch,np
from torch import nn
from torch.nn.utils import remove_spectral_norm
import time
class Aligned(nn.Module):
 def __init__(self,conv):
  super().__init__()
  self.size=conv.out_channels
  weight=conv.weight.detach()
  x,y,r,s,t=weight.shape
  self.typ=weight.dtype
  self.ii=(-y)%8;self.oo=(-x)%8
  # Tensor cores prefer groups of eight. Zeroes contribute nothing on either axis.
  filt=torch.nn.functional.pad(weight,(0,0,0,0,0,0,0,self.ii,0,self.oo))
  self.filt=filt.half().contiguous(memory_format=torch.channels_last_3d)
  self.bias=torch.nn.functional.pad(conv.bias.detach(),(0,self.oo)).half()
  self.pad=conv.padding
 def forward(self,x):
  x=x.half()
  if self.ii:x=torch.nn.functional.pad(x,(0,0,0,0,0,0,0,self.ii))
  x=x.contiguous(memory_format=torch.channels_last_3d)
  y=torch.nn.functional.conv3d(x,self.filt,self.bias,padding=self.pad)
  return y[:,:self.size].contiguous()
class Projector(Studio):
 def __init__(self,*args,variant='record',**kwargs):
  super().__init__(*args,**kwargs)
  self.variant=variant
  self.graph=None
  if variant!='plain':
   self.freeze()
  if variant in ('align','align_live','aligned','full','aligncold'):
   dn=self.W.dense_motion_network
   dn.mask=Aligned(dn.mask)
  if variant in ('aligned','wide','full'):
   self.W.dense_motion_network.hourglass.register_forward_hook(lambda module,inputs,out:out.contiguous())
   for mod in self.W.modules():
    if isinstance(mod,nn.Conv3d):
     mod.to(memory_format=torch.channels_last_3d)
  if variant in ('full','wide','flat'):
   for m in (self.W,self.G):
    for mod in m.modules():
     if isinstance(mod,nn.Conv2d):
      mod.to(memory_format=torch.channels_last)
  if variant in ('tune','aligncold'):
   torch.backends.cudnn.benchmark=True
   torch.backends.cudnn.benchmark_limit=4
 def freeze(self):
  for group in [self.W,self.G]:
   for mod in group.modules():
    if hasattr(mod,'weight_orig'):
     remove_spectral_norm(mod)
 def core(self):
  with torch.device(self.device),torch.autocast('cuda',dtype=torch.float16,cache_enabled=False):
   warped=self.W(self.feature.expand(self.batch,-1,-1,-1,-1),kp_driving=self.driver,kp_source=self.source.expand(self.batch,-1,-1))
   video=self.G(warped['out'])
   return (video[:,:,:,64:448].float()*255.+.5).clamp_(0,255).permute(0,2,3,1).contiguous().to(torch.uint8)
 @torch.inference_mode()
 def shoot(self,i,controls):
  if self.variant in ('plain','raw','align_live'):return super().shoot(i,controls)
  m=self.cast(i);n=len(controls)
  if n<self.batch:controls=np.pad(controls,((0,self.batch-n),(0,0)),mode='edge')
  xd=step(m,torch.as_tensor(controls,device=self.device,dtype=torch.float32))
  if self.graph is None:
   self.driver=xd.clone();self.source=m['xs'].clone();self.feature=m['feature'].clone()
   self.stream=torch.cuda.Stream()
   self.stream.wait_stream(torch.cuda.current_stream())
   with torch.cuda.stream(self.stream):
    for _ in range(3):self.core()
   torch.cuda.current_stream().wait_stream(self.stream)
   self.graph=torch.cuda.CUDAGraph()
   with torch.cuda.graph(self.graph,stream=self.stream):
    self.frames=self.core()
  self.driver.copy_(xd);self.source.copy_(m['xs']);self.feature.copy_(m['feature'])
  self.graph.replay()
  return self.frames[:n].cpu().numpy()
def benchmark(batch,n,variants):
 import gc
 for variant in variants:
  start=time.perf_counter();torch.cuda.empty_cache()
  torch.cuda.reset_peak_memory_stats()
  print('VARIANT',variant,flush=True)
  studio=Projector(batch=batch,variant=variant)
  x=np.zeros((n,14),np.float32)
  x[:,0]=np.linspace(-2,2,n);x[:,3]=np.sin(np.linspace(0,np.pi*2.7,n))*.009+.011
  x[:,6]=np.clip(np.cos(np.linspace(0,np.pi*5,n)),0.,1.)**5*.016
  for q in range(2):
   pre=studio.shoot(1,x[:batch])
  output=[]
  t=time.perf_counter()
  for j in range(0,n,batch):
   output.append(studio.shoot(5 if j>=n//2 else 1,x[j:j+batch]))
  torch.cuda.synchronize()
  elapsed=time.perf_counter()-t
  y=np.concatenate(output)
  if variant=='plain':ref=y.copy()
  error=np.abs(y.astype(np.int16)-ref)
  print('SPEED',variant,batch,round(n/elapsed,2),'fps',round(torch.cuda.max_memory_reserved()/1e6),'MiB','duration',round(time.perf_counter()-start,2),'mean/p999/max',round(error.mean(),3),np.percentile(error,99.9),error.max(),flush=True)
  del studio
  gc.collect()
if __name__=='__main__':
 import sys
 benchmark(int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]or['plain','record','align','wide','full'])

