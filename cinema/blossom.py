"""Geometry and optical passes for chapters 23 and 27. Static curved meshes receive moving sun shadows."""
from continuity import *
from pathlib import Path
import math,random,numpy as np,moderngl as gl
from PIL import Image,ImageDraw
from engraving import print_glyph
from math import sin,cos,pi,sqrt,tau
V=lambda *v:np.array(v,dtype=float)
X=V(1,0,0);Y=V(0,1,0);Z=V(0,0,1)
def normalize(v):
 return v/max(np.linalg.norm(v),1e-7)
def turn(v,axis,ang):
 a=normalize(axis)
 return v*cos(ang)+np.cross(a,v)*sin(ang)+a*np.dot(a,v)*(1.-cos(ang))
def frame(v):
 a=normalize(v);b=normalize(np.cross(a,Y if abs(a[1])<.91 else X))
 return b,np.cross(b,a)
def shape(cols,rows):
 # Unit grid shared by the leaves, limbs, silk, stamen spheres and wing patches.
 ids=[];verts=[]
 for iy in range(rows+1):
  for ix in range(cols+1):
   verts.append([ix/cols,iy/rows])
   if not (ix and iy):continue
   k=len(verts)-1
   ids.extend([k-cols-2,k-cols-1,k,k,k-1,k-cols-2])
 return np.asarray(verts,'f4'),np.asarray(ids,'u4')
PINK=(.948,.384,.455)
CHALK=(.996,.779,.672)
POME=(.828,.044,.015)
FLOWER=(.954,.139,.242)
GRASS=(.089,.191,.067)
LIGHT=(.34,.46,.103)
INK=(.023,.036,.047)
EARTH=(.128,.066,.046)
BRASS=(.76,.389,.094)
JADE=(.817,.876,.694)
def glyphs():
 mask=Image.new('L',(1024,1024))
 pen=ImageDraw.Draw(mask)
 chap=json.loads((SRC/'literature.json').read_text(encoding='utf8'))['chapters'][22]['body']
 for col,s in enumerate(('會眞記','落紅成陣')):
  assert s in chap
  for j,c in enumerate(s):print_glyph(pen,256+col*512,512+(j-(len(s)-1)*.5)*(886/len(s)),c,302 if not col else 231)
 return mask
class Bower:
 def __init__(self,scene):
  self.i=scene;self.r=random.Random(4207+scene*913)
  self.instances=[[],[]]
  self.table=scene in (0,2)
  self.stream=scene in (1,5,6)
  self.field=scene in (3,7,8,9,10)
  self.create()
 def S(self,x,y,z,k,pos,paint,mode=0,bend=0.,stem=0.,group=0):
  self.instances[group].append([*pos,k,*x,bend,*y,mode,*z,stem,*paint,self.r.random()])
 def line(self,a,b,w,c=EARTH,mode=0,taper=.92,h=0.):
  y=b-a;x,z=frame(y)
  self.S(w*x,y,w*z,2,a,c,mode,taper,h)
 def gem(self,a,w,h,d,c,mode=0,k=3):
  self.S(X*w,Y*h,Z*d,k,a,c,mode)
 def leaf(self,a,axis,up,size,col=GRASS,mode=3,kind=1,bend=.08,ratio=.26):
  y=normalize(axis);x=normalize(np.cross(y,up));z=np.cross(x,y)
  self.S(x*ratio*size,y*size,z*size,kind,a,col,mode,bend,self.r.uniform(.35,.98))
 def loose(self,p,size,color,mode=0,normal=Y,amount=.066):
  rnd=self.r.uniform
  x,z=frame(normal);ang=rnd(0,tau)
  y=normalize(cos(ang)*x+sin(ang)*z+normal*rnd(-amount,amount));x=normalize(np.cross(y,normal));up=np.cross(x,y)
  self.S(x*size*rnd(.29,.45),y*size,up*size,0,p,color,mode,rnd(.056,.26),rnd(.5,1.))
 def bloom(self,p,d,size,tone):
  r=self.r;d=normalize(d);x,z=frame(d)
  for i in range(5):
   theta=tau*(i*.2+r.uniform(-.009,.009))
   ray=x*cos(theta)+z*sin(theta)
   self.leaf(p,ray+d*r.uniform(.12,.61),d,size*r.uniform(.89,1.08),tone,3,0,r.uniform(.022,.155),.56)
  self.gem(p,size*.128,size*.127,size*.128,(.55,.108,.059),3)
  for _ in range(10):
   ray=x*r.uniform(-.37,.37)+z*r.uniform(-.37,.37)
   tip=p+size*(ray+d*r.uniform(.25,.47))
   self.line(p,tip,.0047*size,(.84,.39,.114),3)
   self.gem(tip,.022*size,.029*size,.017*size,(1.,.61,.131),3)
 def limb(self,start,end,w,flowers=4,lace=False):
  r=self.r;orig=start;axis=end-start
  ext=V(3.4 if start[0]>0 else -3.4,start[1]+.586,start[2]-.46)
  self.line(ext,start,w*1.61,(.062,.026,.017),3,.67)
  n=8
  for i in range(n):
   cur=start+(i+1)*axis/n+V(r.uniform(-.026,.027),r.uniform(-.011,.013),r.uniform(-.022,.025))
   self.line(orig,cur,w*(1.-.57*i/n),(.061,.024,.017),3,.926)
   a=normalize(axis)
   for j in range(2):
    tip=cur+V(r.uniform(-.072,.061),r.uniform(-.07,.115),r.uniform(-.075,.084))
    self.line(cur,tip,w*.247,(.147,.044,.062),3,.62)
    self.leaf(tip,tip-cur+V(.057,.04,.036),Y,r.uniform(.045,.093),LIGHT if i%2 else GRASS,3)
    if i>=n-flowers and (j or r.random()<.67):
     self.bloom(tip,V(r.uniform(-.636,.604),r.uniform(.2,1.),r.uniform(.24,1.)),r.uniform(.046,.081),r.choice([PINK,CHALK,(.925,.59,.546)]))
    else:self.gem(tip,.012,.014,.011,FLOWER,3)
   if lace and i in (1,5):
    for s in (-1,1):
     self.S(X*.023,-Y*(.344 if s>0 else .36),Z,5,cur,r.choice([(.756,.062,.016),(.199,.482,.513),(.722,.351,.068),(.851,.473,.463)]),3,s*.19,r.random(),1)
   orig=cur
  tip=orig+normalize(axis)*.166+V(-.02,.029,.012)
  self.line(orig,tip,w*.513,(.086,.037,.017),3,.13)
  self.leaf(tip,tip-orig+V(.0,.106,.032),Y,.097,LIGHT,3)
  self.bloom(tip,V(.33,.68,.591),.056,r.choice([CHALK,PINK]))
 def forest(self):
  r=self.r
  for j in range(7):
   x=r.uniform(-2.6,2.6);z=r.uniform(-2.7,-1.1)
   self.limb(V(x,1.34,z),V(x+r.uniform(-1.,1.),r.uniform(.223,1.),z+.4),.038,2)
 def butterfly(self,k):
  d=.844 if k==4 else .63
  p=V(0,0,0)
  tip=Y*.095*d;root=-Y*.062*d
  self.line(root,tip,.01*d,INK,k,.82)
  self.gem(tip,.014*d,.014*d,.015*d,(.052,.027,.028),k)
  self.gem(Y*.036*d,.011*d,.037*d,.018*d,INK,k)
  for side in (-1.,1.):
   m=tip+d*V(side*.029,.045,.015);e=m+d*V(side*.017,.011,-.003)
   self.line(tip,m,.00107*d,INK,k);self.line(m,e,.0008*d,INK,k)
   self.gem(e,.0016*d,.004*d,.0016*d,INK,k)
   self.S(side*X*d,Y*d,Z*d,6,p,JADE,k,side,float(k),1)
   self.S(side*X*d,Y*d,Z*d,7,p,(.538,.796,.637),k,side,float(k),1)
 def books(self):
  # A closed, stitched edition with a separate label or an open spread on the rock.
  def surface(o,a,b,col,k=9,which=0.):
   self.S(a,b,normalize(np.cross(a,b)),k,o,col,0,which)
  spread=self.i==0
  a=V(.82,0,-.201);b=V(.253,0,1.096)
  loc=(.0 if spread else -.14)*X-.52*b+Y*.043
  for side in ([-1,1]if spread else[1]):
   origin=loc if side>0 else loc-a
   ivory=(.785,.61,.39)
   blue=(.026,.039,.072)
   bottom=origin-Y*.037
   surface(bottom,a,b,blue)
   surface(bottom,a,Y*.036,ivory)
   surface(bottom+b,a,Y*.036,ivory)
   surface(bottom+a,b,Y*.036,ivory)
   surface(bottom,b,Y*.036,ivory)
   surface(origin,a,b,ivory if spread else blue,9,(-2. if side<0 else -1.) if spread else 2.)
   if spread:
    for j in range(2):
     surface(origin+a*.051+b*(.065+.862*j)+Y*.0015,a*.90,b*.0027,(.32,.101,.035))
    surface(origin+a*.051+b*.065+Y*.0013,a*.003,b*.862,(.32,.101,.035))
    surface(origin+a*.951+b*.065+Y*.0013,a*.003,b*.862,(.32,.101,.035))
    if side==1:surface(origin+a*.353+b*.104+Y*.0029,a*.398,b*.773,JADE,10,1.)
    continue
   label=origin+a*.116+b*.076+Y*.0014
   surface(label,a*.265,b*.502,(.87,.73,.52))
   surface(label+a*.009+b*.012+Y*.0012,a*.247,b*.478,JADE,10,0.)
   for f in (.066,.279,.469,.719,.935):
    s=origin+a*.927+b*f+Y*.003
    self.line(s,s+a*.073,.0024,CHALK)
    self.line(s+a*.073,s+a*.073-Y*.04,.0024,CHALK)
   self.line(origin+a*.927+Y*.003+b*.066,origin+a*.927+Y*.003+b*.935,.00156,CHALK)
 def spade(self):
  # A slim handled flower hoe chinned into the ground beside the mound.
  foot=V(-.358,.008,.143);top=V(-.915,1.016,-.066)
  self.line(foot,top,.021,(.385,.136,.034),0,.78,1.)
  self.line(foot,foot+.084*(top-foot),.023,BRASS)
  shaft=foot-.076*Z
  self.line(shaft,foot+.089*Z,.024,(.127,.083,.058))
  self.S(V(.194,-.004,.018),V(-.021,.003,.167),Y,11,shaft,(.241,.229,.192),0,.27)
  for h in (.126,.138,.173,.878,.933):
   p=foot+h*(top-foot);self.line(p,p+.017*(top-foot),.022 if h<.7 else .018,BRASS)
  hook=foot+.52*(top-foot)
  end=hook+V(.064,-.233,.098)
  self.line(hook,end,.0035,(.748,.212,.12))
  self.line(hook,end-.031*X,.0021,CHALK)
  self.gem(end-Y*.124,.103,.118,.074,(.729,.406,.331),0,12)
  for side in (-1,1):
   self.gem(end+X*.037*side,.036,.019,.015,(.647,.057,.024))
   strand=end+V(.072*side,-.114,.048)
   self.line(end,strand,.0023,BRASS)
   self.line(strand,strand+V(.005,-.071,.026),.004,(.747,.039,.017))
  self.gem(end-.023*Y,.058,.029,.044,(.585,.127,.068))

 def create(self):
  r=self.r
  if self.table:self.books()
  if self.field and self.i!=7:self.spade()
  if self.i in (5,6):
   self.butterfly(4);self.butterfly(5)
  if self.i in (4,5,10):self.forest()
  if self.i==4:
   self.limb(V(-.941,.931,-.154),V(.204,.64,-.052),.022,7,True)
   self.limb(V(1.,.61,-.22),V(.261,.396,.036),.018,7,True)
   self.limb(V(.72,.836,-.34),V(-.115,.787,.115),.026,4)
  elif self.i in (5,6):
   self.limb(V(-1.16,.274,.047),V(-.433,.438,-.216),.014,4)
   self.limb(V(.73,-.072,-.34),V(.468,.166,-.061),.012,4)
  else:
   for j,s in enumerate((-1.,1.)):
    self.limb(V(1.44*s,1.316,-.927),V(.239*s,.696+j*.244,-.176),.024,5)
  types=[PINK,FLOWER,CHALK,(.95,.484,.428)] if self.i<7 else [POME,(.749,.056,.113),FLOWER,(.986,.219,.424)]
  if self.field or self.table:
   for _ in range(266 if self.field else 122):
    p=V(r.uniform(-1.54,1.54),.0025,r.uniform(-1.38,.86))
    if self.table and -.13<p[0]<.94 and abs(p[2])<.679:continue
    if self.i==0 and -.97<p[0]<.94 and abs(p[2])<.71:continue
    p[1]+=.054*math.exp(-14.*(p[0]**2+2*p[2]**2)) if self.field else 0.
    self.loose(p,r.uniform(.029,.094),r.choice(types),amount=.025)
   if self.field:
    for _ in range(168):
     p=V(r.gauss(.04,.158),0.,r.gauss(.034,.115))
     p[1]=.006+r.uniform(0,.018)+.054*math.exp(-14.*(p[0]**2+2*p[2]**2))
     self.loose(p,r.uniform(.041,.077),r.choice(types),amount=.47)
   if self.table:
    for _ in range(24 if self.i==0 else 9):
     p=V(r.uniform(-.521 if self.i==0 else .01,.52),.049,r.uniform(-.459,.424))
     if self.i==0 and .132<p[0]<.754:continue
     self.loose(p,r.uniform(.031,.079),r.choice(types),amount=.3)
  if self.stream:
   for _ in range(79):
    p=V(r.uniform(-2.32,1.635),.007,r.uniform(-1.612,1.37))
    self.loose(p,r.uniform(.029,.081),r.choice(types),2,amount=.04)
  if self.field or self.stream or self.i==4:
   for _ in range(361):
    x=r.uniform(-2.2,2.2);z=r.uniform(-2.,.7)
    if abs(x)<.76 and z>-.82 or self.i==8 and x<-.44 and z>-.16:continue
    if self.stream and abs(x)<1.1:continue
    p=V(x,.001,z)
    for _ in range(r.randrange(2,6)):
     stem=V(r.uniform(-.48,.48),1.,r.uniform(-.46,.46))
     self.leaf(p,stem,V(.347,.2,1.),r.uniform(.051,.406),r.choice([GRASS,LIGHT,(.063,.133,.029)]),3,1,r.uniform(-.49,.23),r.uniform(.016,.08))
  density=[191,21,67,42,50,15,26,117,68,72,184][self.i]
  for _ in range(density):
   p=V(r.uniform(-2.22,1.2),r.uniform(0.,2.2),r.uniform(-1.01,1.113))
   self.loose(p,r.uniform(.03,.081),r.choice(types),1,amount=.87)
def setval(program,name,val):
 if name in program:program[name].value=val
class Set:
 def __init__(self,ctx,script,w,h,scene,k):
  self.ctx=ctx;self.shape=(int(w),int(h));self.items=[]
  self.scene=scene
  self.progs=[]
  self.make={}
  self.mesh=[]
  self.k=k
  def reg(p):self.items.append(p);return p
  common=script('common')+'\n'+script('botany')
  vertex=common.replace('out vec4 color;','')+'\n'+script('botany-v')
  def shader(vert,frag):
   p=reg(ctx.program(vertex_shader=vert,fragment_shader=frag))
   for name,layer in [('noise3',0),('noise2',1),('engraving',2),('paperType',3),('titleInk',4),('sunMap',5),('filmImage',6),('sceneDepth',7)]:setval(p,name,layer)
   setval(p,'scene',scene);setval(p,'resolution',(w,h))
   self.progs.append(p)
   return p
  orchard=Bower(scene)
  label=glyphs();self.mask=reg(ctx.texture(label.size,1,label.tobytes(),dtype='f1'))
  self.mask.build_mipmaps();self.mask.repeat_x=False;self.mask.repeat_y=False
  self.drawmain=shader(vertex,common+'\n'+script('botany-f'))
  self.drawdepth=shader(vertex,'#version 430\nvoid main(){}')
  self.plane=reg(ctx.vertex_array(shader(script('quad'),common+'\n'+script('bank')),[]))
  self.lens=reg(ctx.vertex_array(shader(script('quad'),common+'\n'+script('aperture')+'\n'+script('finish')),[]))
  self.map=reg(ctx.depth_texture((1536,1536)));self.map.compare_func='';self.map.repeat_x=False;self.map.repeat_y=False
  self.sky=reg(ctx.framebuffer(depth_attachment=self.map))
  self.picture=reg(ctx.texture(self.shape,4,dtype='f2'));self.picture.repeat_x=False;self.picture.repeat_y=False
  self.depth=reg(ctx.depth_texture(self.shape));self.depth.compare_func='';self.depth.repeat_x=False;self.depth.repeat_y=False
  self.fb=reg(ctx.framebuffer([self.picture],self.depth))
  for j,row in enumerate(orchard.instances):
   if not row:continue
   vertices,cells=shape(8 if not j else 38,7 if not j else 31)
   vb=reg(ctx.buffer(vertices.tobytes()));idx=reg(ctx.buffer(cells.tobytes()))
   buf=reg(ctx.buffer(np.array(row,'f4').tobytes()))
   attrs=[(vb,'2f','grid'),(buf,'4f 4f 4f 4f 4f /i','slot','X','Y','Z','pigment')]
   self.mesh.append((reg(ctx.vertex_array(self.drawdepth,attrs,index_buffer=idx,skip_errors=True)),reg(ctx.vertex_array(self.drawmain,attrs,index_buffer=idx)),len(row)))
 def draw(self,fbo,u,frames):
  ctx=self.ctx
  for p in self.progs:
   setval(p,'u',u);setval(p,'time',u*frames/24);setval(p,'fid',int(round(u*frames)))
  setval(self.drawdepth,'lightingPass',1)
  setval(self.drawmain,'lightingPass',0)
  ctx.enable(gl.DEPTH_TEST);ctx.depth_func='<=';ctx.disable(gl.CULL_FACE)
  self.mask.use(4)
  self.sky.use();self.sky.clear(depth=1.)
  for d,c,q in self.mesh:d.render(instances=q)
  self.fb.use();self.fb.clear(0,0,0,1,depth=1.);self.map.use(5)
  self.plane.render(mode=gl.TRIANGLES,vertices=3)
  for d,c,q in self.mesh:c.render(instances=q)
  ctx.disable(gl.DEPTH_TEST)
  fbo.use();self.picture.use(6);self.depth.use(7);self.lens.render(mode=gl.TRIANGLES,vertices=3)
 def release(self):
  for v in reversed(self.items):v.release()
  self.items.clear()

