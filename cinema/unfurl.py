"""Original 3D prop cinematography. All geometry, clouds, light and camera rendered from source."""
from continuity import *
import os,sys,subprocess,time,moderngl as gl,numpy as np,imageio_ffmpeg
from pathlib import Path
from PIL import ImageFont,Image,ImageDraw
D=ROOT/'macro'
OUTM=ROOT/'inserts'
GLSL=D/'gl'
QA=ROOT/'qa'
FF=imageio_ffmpeg.get_ffmpeg_exe()
def script(name):return (GLSL/(name+'.glsl')).read_text(encoding='utf8')
def seconds(k):
 b,part=k[:-2],k[-1]
 beat=next(x for x in BEATS if key(x)==b)
 return next(a['span']for a in edit(beat,0)[1]if a['k']==k)
def rand(a=0):return np.random.default_rng(69135+a)
def params(w,h):return np.eye(4,dtype='f4')
def main(args):
 glctx=gl.create_standalone_context(require=430)
 print(glctx.info['GL_RENDERER'],flush=True)
 W=1280 if not args.width else args.width
 H=W*9//16
 sw,sh=W*args.aa,H*args.aa
 target=glctx.texture((sw,sh),4,dtype='f1');fbo=glctx.framebuffer([target]);fbo.use()
 if args.aa==2:
  target.filter=(gl.LINEAR,gl.LINEAR)
  scaled=glctx.texture((W,H),4,dtype='f1')
  final=glctx.framebuffer([scaled])
  resolve=glctx.program(vertex_shader=script('quad'),fragment_shader="""#version 430
   out vec4 color;
   uniform sampler2D image2x;
   void main(){color=textureLod(image2x,2.*gl_FragCoord.xy/vec2(textureSize(image2x,0)),0.);}
  """)
  resolve['image2x'].value=7
  downscale=glctx.vertex_array(resolve,[])
 else:final=fbo
 program,vao=None,None
 rng=rand()
 # Periodic differentiable volumes. A single high-quality lattice is sampled by all materials.
 nval=rng.integers(0,256,size=(128,128,128),dtype=np.uint8)
 field=glctx.texture3d((128,128,128),1,data=nval.tobytes(),dtype='f1')
 field.repeat_x=field.repeat_y=field.repeat_z=True
 field.filter=(gl.LINEAR,gl.LINEAR);field.use(0)
 dust2D=rng.integers(0,256,size=(512,512,4),dtype=np.uint8)
 tile=glctx.texture((512,512),4,data=dust2D.tobytes(),dtype='f1')
 tile.repeat_x=tile.repeat_y=True;tile.filter=(gl.LINEAR,gl.LINEAR);tile.use(1)
 OUTM.mkdir(parents=True,exist_ok=True);QA.mkdir(parents=True,exist_ok=True)
 from engraving import masks,paper_masks,sign_masks
 jadeType=masks(glctx,2)
 paperType=paper_masks(glctx,3)
 sealType=sign_masks(glctx,4)
 letters=None;plaques=None
 shots=json.loads((D/'shots.json').read_text(encoding='utf8'))
 done=0;nf=0;prev='';artist=None
 start=time.perf_counter()
 for k in args.shot.split(',')if args.shot else shots:
  shell,scene=shots[k][:2]
  path=OUTM/(k+'.mp4')
  if not args.force and not args.at and path.exists():continue
  if artist:
   artist.release();artist=None
  if shell=='bloom':
   from blossom import Set
   artist=Set(glctx,script,sw,sh,scene,k)
  elif shell!=prev:
   if vao:vao.release();program.release()
   frag='\n'.join(script(x)for x in ['common',shell,'finish'])
   program=glctx.program(vertex_shader=script('quad'),fragment_shader=frag)
   vao=glctx.vertex_array(program,[])
   prev=shell
  def uniform(name,value):
   if name in program:program[name].value=value
  if not artist:
   series=shell in ('letters','embers','veils','lamp','frost','zither')
   if series and not letters:letters=sign_masks(glctx,4,True)
   field.use(0);tile.use(1);jadeType.use(2);paperType.use(3)
   if shell=='arch' and not plaques:plaques=sign_masks(glctx,4,'arch')
   (plaques if shell=='arch' else letters if series else sealType).use(4)
   uniform('signs',4);uniform('paperType',3);uniform('engraving',2);uniform('noise3',0);uniform('noise2',1);uniform('resolution',(sw,sh));uniform('scene',scene)
  frames=seconds(k)
  samples=list(map(float,args.at.split(',')))if args.at else None
  v=None;framepath=path.with_suffix('.render.mp4')
  if not samples:
   assert W==1280 and H==720
   flags=[FF,'-hide_banner','-v','error','-nostdin','-y','-f','rawvideo','-pix_fmt','rgba','-s',f'{W}x{H}','-r','24','-i','pipe:0',
     '-an','-filter_threads','1','-vf','scale=in_range=full:out_range=limited:out_color_matrix=bt709,format=yuv420p','-c:v','libx264','-threads','4','-crf','12','-preset','fast','-g','24',
     '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart',str(framepath)]
   v=subprocess.Popen(flags,stdin=subprocess.PIPE)
  t=time.perf_counter();print('MACRO',k,frames,flush=True)
  for num in range(len(samples)if samples else frames):
   u=samples[num]if samples else num/(frames-1)
   if artist:
    artist.draw(fbo,u,frames)
   else:
    fbo.use()
    uniform('time',u*frames/24);uniform('u',u);uniform('fid',int(round(u*frames)))
    vao.render(mode=gl.TRIANGLES,vertices=3)
   if args.aa==2:
    final.use();target.use(7);downscale.render(mode=gl.TRIANGLES,vertices=3)
   pixels=final.read(components=4,alignment=1)
   if v:v.stdin.write(pixels)
   else:
    # Save raw rendered output for QA; no edits to source imagery or portraits.
    shot=Image.frombytes('RGBA',(W,H),pixels)
    shot.save(QA/f'{k}-v{num}.png')
   nf+=1
  if v:
   v.stdin.close()
   if v.wait()!=0:raise IOError(str(framepath))
   os.replace(framepath,path)
  done+=1
  print('MACRO_OK',k,round(time.perf_counter()-t,2),round(nf/(time.perf_counter()-start),2),'fps',flush=True)
  if (QA/'macro.stop').exists():break
 if artist:artist.release()
 glctx.release()
if __name__=='__main__':
 import argparse
 p=argparse.ArgumentParser()
 p.add_argument('--shot',default='');p.add_argument('--at',default='')
 p.add_argument('--aa',type=int,default=1,choices=[1,2])
 p.add_argument('--width',default=0,type=int);p.add_argument('--force',action='store_true')
 main(p.parse_args())

