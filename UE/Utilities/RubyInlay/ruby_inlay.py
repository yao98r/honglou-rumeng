"""Fine fittings and textiles. Replace no navigation, structural footprint, room key or original face.
New work is consolidated into the existing furniture and high-detail shell meshes."""
import json, math, struct, zlib, random
from collections import Counter, defaultdict
from pathlib import Path
import numpy as np
from ruby_qin import Mesh, FACE, VERT, TILE, POSE, parts, xyz, world, local, check
from ruby_qin import add,sub,dot,cross,mul,unit,UP
from math import cos,sin,tau,pi,sqrt
PLANS=defaultdict(list)
REPORT={}
VEC=(1.,1.,1.)
JIN=(.992,.882,.676)
ROOT=(.763,.529,.41)
ANTIQUE=(.751,.703,.633)
BRONZE=(.753,.903,.795)
GARNET=(.831,.249,.142)
HONEY=(.999,.649,.232)
HERB=(.258,.532,.427)
BLUE=(.254,.437,.523)
ROYAL=(.322,.438,.782)
PEARL=(.91,.926,.819)
TINT=[GARNET,HERB,BLUE,ROYAL,(.462,.626,.606),HONEY,(.573,.34,.452),(.815,.392,.211),(.759,.414,.185),(.822,.332,.41)]
FWD=(0.,0.,1.);RIGHT=(1.,0.,0.)
def size(a):return sqrt(dot(a,a))
def sgpow(x,a):return math.copysign(abs(x)**a,x)
def lerp(a,b,t):return add(mul(a,1-t),mul(b,t))
def basis(d):
 d=unit(d)
 a=unit(cross(d,RIGHT if abs(d[0])<.85 else UP))
 return a,unit(cross(d,a))
def ref(d,x,y):
 a,b=basis(d)
 return add(mul(a,x),mul(b,y))
def point(ctr,x,y,z):return (ctr[0]+x,ctr[1]+y,ctr[2]+z)
class Details(Mesh):
 def __init__(self):
  super().__init__()
  self.tags=Counter()
 def linework(self,pts,r,key=30,c=JIN,sides=5,fx=0):
  # Continuous swept moulding. Sharing the section rings eliminates detached rod caps.
  prev=None;side=None
  for i,pos in enumerate(pts):
   axis=unit(sub(pts[min(len(pts)-1,i+1)],pts[max(0,i-1)]))
   if side is None:side=basis(axis)[0]
   else:side=unit(sub(side,mul(axis,dot(side,axis))))
   edge=unit(cross(axis,side))
   width=r[i] if isinstance(r,(list,tuple))else r
   row=[]
   for j in range(sides):
    theta=tau*j/sides
    v=add(mul(side,cos(theta)),mul(edge,sin(theta)))
    row.append(self.vertex(add(pos,mul(v,width)),v,(j/sides,i*.115),key,c,fx))
   if prev is not None:
    for j in range(sides):self.quad(prev[j-1],prev[j],row[j],row[j-1])
   prev=row
 def cushion(self,ctr,r,key=32,c=PEARL,fx=0,p=1.,n=12,t=6):
  # Elliptical shell with coherent vertex normals, distinct poles and a UV seam.
  def pos(a,b):
   x=math.cos(a)*math.cos(b);y=math.sin(b);z=math.sin(a)*math.cos(b)
   g=tuple(sgpow(u,p) for u in (x,y,z))
   norm=unit(tuple(sgpow(u,2.-p)/s for u,s in zip((x,y,z),r)))
   v=tuple(x0+s*u for x0,s,u in zip(ctr,r,g))
   return v,norm
  low=self.vertex(point(ctr,0.,-r[1],0.),(0,-1.,0.),(.5,0.),key,c,fx)
  high=self.vertex(point(ctr,0.,r[1],0.),UP,(.5,1.),key,c,fx)
  prev=[]
  for j in range(1,t):
   u=j/t
   beta=(u-.5)*pi
   ring=[]
   for i in range(n+1):
    a,b=pos(tau*i/n,beta)
    k=self.vertex(a,b,(i/n,u),key,c,fx);ring.append(k)
    if i==0:continue
    if not prev:self.tri(low,ring[i-1],ring[i])
    else:self.quad(prev[i-1],prev[i],ring[i],ring[i-1])
    if j==t-1:self.tri(high,ring[i],ring[i-1])
   prev=ring
 def flower(self,center,normal,r,col,N=6,clay=False):
  self.tags['flower']+=1
  a,b=basis(normal)
  for j in range(N):
   th=tau*j/N
   d=add(mul(a,math.cos(th)),mul(b,math.sin(th)))
   out=add(mul(d,.52*r),mul(normal,.129*r))
   side=mul(cross(normal,d),.317*r)
   root=add(center,mul(normal,.019*r))
   m=add(center,out)
   peak=add(m,add(out,mul(normal,.083*r)))
   A=add(m,side);B=sub(m,side)
   base=add(m,mul(normal,.146*r))
   for p,q in ((root,A),(A,peak),(peak,B),(B,root)):
    self.face((base,p,q),normal,12 if clay else 28,col)
  self.cushion(add(center,mul(normal,r*.242)),(.139*r,.139*r,.139*r),30,JIN,0,1.,7,4)
 def badge(self,x,y,z,r,metal,bud,n=8):
  self.tags['roundel']+=1
  self.rod((x,y,z-.013),(x,y,z),r,13,ROOT,18)
  self.rod((x,y,z),(x,y,z+.0023),.855*r,32,bud,16)
  self.rod((x,y,z+.0024),(x,y,z+.0048),.291*r,30,metal,10)
  points=[]
  for j in range(41):
   a=tau*j/40;d=(.611-.166*math.cos(a*n))*r
   points.append((x+d*cos(a),y+d*sin(a),z+.0037))
  self.linework(points,.0022,30,metal,4)
 def loop(self,s,r0,center,tint,yoff=0.):
  points=[]
  for i in range(23):
   b=tau*i/22
   points.append(point(center,r0*sin(b),r0*cos(b)*1.37+yoff,.0032*sin(2*b)+s*.0011))
  self.linework(points,.0023,28,tint)
 def tassel(self,anchor,tint,n=9):
  self.tags['tassel']+=1
  x,y,z=anchor
  self.rod((x,y,z-.067),(x,y,z),.0062,31,ANTIQUE,8)
  self.rod((x,y+.005,z),(x,y-.093,z),.0047,28,tint,7)
  self.loop(1,.017,(x,y-.045,z),tint,.001)
  self.loop(-1,.012,(x,y-.035,z),JIN,-.008)
  for h,r,k,c in [(.0,.012,30,JIN),(.072,.011,30,ANTIQUE),(.091,.016,32,(.47,.76,.606)),(.112,.0085,30,JIN)]:
   self.cushion((x,y-h,z),(r,r,r),k,c,0,1.,9,5)
  self.rod((x,y-.111,z),(x,y-.132,z),.0072,31,JIN,10,.0174)
  self.rod((x,y-.131,z),(x,y-.237,z),.0127,28,tint,9,.019)
  for j in range(n):
   a=tau*j/n
   c=JIN if j%5==0 else tint
   self.rod((x+.013*cos(a),y-.13,z+.013*sin(a)),(x+.0238*cos(a),y-.238-.006*cos(3*a),z+.0238*sin(a)),.0029,28,c,4,.00147)
 def fourpost(self,i):
  # The two gilded seams pick out the existing upper pierced band; the inner tracery is retained.
  plain=i>=46
  span=1.09 if plain else 1.275
  high=2.16 if plain else 2.32
  edge=.70 if plain else .83
  frame=12 if i in (37,40,41,43,46,47) else 13
  tone=TINT[(i-36)%len(TINT)]
  self.tags['bedframe']+=1
  for sign in (-1,1):
   x=sign*(span-.077)
   for y in (.069,.323,.421,high-.112):
    self.box((x,y,edge-.038),(.083,.019,.081),31 if plain else 30,ANTIQUE)
   if not plain:
    self.box((x,1.17,edge-.031),(.026,1.405,.038),frame,ANTIQUE)
    for h in (.511,1.94):
     self.badge(x,h,edge-.001,.031,ANTIQUE,tone,5)
    self.tassel((sign*(span-.318),high-.186,edge+.016),tone)
  if plain:
   self.box((0.,high-.021,edge+.001),(span*2-.046,.007,.009),13,ROOT)
   return
  z=edge-.037
  for y in (high-.208,high-.08):
   self.box((0.,y,z-.007),(2.391,.022,.027),frame,(.761,.742,.657))
   self.box((0.,y+.001,z+.008),(2.387,.0033,.004),30,ANTIQUE)
  if i in (36,37,38,39,42,44,45):
   for a in range(-3,4):
    self.badge(a*.332,high-.144,z+.021,.060 if a else .064,JIN,tone,5+i%4)
    for s in (-1,1):
     knots=[]
     for j in range(15):
      q=j/14
      knots.append((a*.332+s*(.053+.113*q),high-.144+(.057*math.sin(1.6*pi*q))*(1. if a%2 else -1.),z+.014))
     self.linework(knots,.00663,frame,(.967,.809,.574),5)
  # A shallow recessed apron, with beaded edges and lacquered bracket ends.
  self.box((0.,.347,.767),(2.348,.084,.032),frame,(.896,.816,.722))
  self.box((0.,.347,.784),(2.197,.049,.006),13,(.966,.749,.668))
  for y in (.315,.378):self.box((0.,y,.787),(2.301,.004,.003),30,ANTIQUE)
  for side in (-1,1):
   for a in (.44,.91):
    self.badge(side*a,.348,.791,.026,ANTIQUE,tone,5)
   for j in range(3):
    x=side*(1.158-.041*j)
    self.box((x,.294+.011*j,.753),(.057,.117-.033*j,.038),frame,ROOT)


 def upholstery(self,ctr,ext,tint,border,fx,seat):
  # Sample all six directions of a single L^p ball, including matching corners.
  # Bias the seat surface down near the middle and turn the bolster back very slightly.
  # This is a removable cover over the original woodwork, inside the same walking obstacle.
  self.tags['satin cover']+=1
  def surface(x):
   f=sum(abs(k)**10 for k in x)**-.1
   u,v,w=(a*f for a in x)
   n=[sgpow(t,9.)/s for t,s in zip((u,v,w),ext)]
   if seat:
    sag=.017*max(0.,v)*max(0.,1-u*u)**2*max(0.,1-w*w)**2
    fold=.0033*math.sin(24.*u+1.1*math.sin(w*4))*abs(w)**10*(1.-u*u)**2
    p=point(ctr,u*ext[0],v*(ext[1]-sag),w*(ext[2]-fold))
    n[0]-=.068*u*max(0.,v)**10*max(0.,1-u*u)*(1.-w*w)**2/ext[0]
    n[2]-=.068*w*max(0.,v)**10*max(0.,1-w*w)*(1.-u*u)**2/ext[2]
   else:
    tuck=.014*max(0.,1.-u*u)**2*max(0.,1.-v*v)**2
    p=point(ctr,u*ext[0],v*ext[1],w*(ext[2]-tuck)-.023*v)
    n[1]+=.023*n[2]/ext[1]
   return p,unit(n)
  div=[26,12,38] if seat else [28,14,16]
  for face in range(3):
   a,b=((2,1),(0,2),(0,1))[face]
   for sign in (-1,1):
    row=None
    for j in range(div[b]+1):
     cur=[]
     for i in range(div[a]+1):
      uv=(2*i/div[a]-1,2*j/div[b]-1)
      q=[0.,0.,0.];q[face]=float(sign);q[a]=uv[0];q[b]=uv[1]
      p,n=surface(q)
      pattern=((p[a]-ctr[a])*1.306+.5,(p[b]-ctr[b])*1.38+.5)
      idx=self.vertex(p,n,pattern,28,tint,fx);cur.append(idx)
      if j and i:self.quad(row[i-1],row[i],cur[i],cur[i-1])
     row=cur
  for k in (-1.,1.):
   curve=[]
   for a,b,ax,by in [(0,2,1,-1),(2,0,1,1),(0,2,-1,1),(2,0,-1,-1)]:
    for j in range(div[a]):
     q=[0.,k*.784,0.]
     q[a]=ax*(j*2./div[a]-1)
     q[b]=float(by)
     p,n=surface(q)
     curve.append(add(p,mul(n,.001)))
   self.linework(curve+[curve[0]],.006,28,border,7)
 def kang(self,i):
  blue=i==2548
  under=(.412,.586,.674) if blue else (.917,.674,.26)
  over=(.38,.564,.644) if blue else (.924,.209,.163)
  border=(.204,.366,.447) if blue else (.976,.795,.407)
  for side in (-1.,1.):
   self.upholstery((side*1.207,.768,.011),(.487,.132,.901),under,border,32 if blue else 31,True)
   self.upholstery((side*1.195,1.024,-.496),(.492,.202,.312),over,border,32 if blue else 31,False)
 def leaf(self,base,end,breadth,col,bend,vein=False):
  self.tags['leaf']+=1
  d=unit(sub(end,base));side=unit(cross(d,(.031,1.,.092)))
  top=unit(cross(side,d))
  m=point(lerp(base,end,.466),0.,bend,0.)
  ridge=add(m,mul(top,breadth*.272))
  for s in (-1.,1.):
   edge=add(m,mul(side,breadth*s))
   for n in (top,mul(top,-1.)):
    for a,b in ((base,ridge),(ridge,end)):
     self.face([a,b,edge],n,28,col)
  if vein:self.linework([base,ridge,end],[.0016,.0012,.00081],28,HERB,4)
 def sprig(self,loc,scale,seed,place):
  # A small, intentionally asymmetric branch arrangement. Each stem enters the vessel.
  rng=random.Random(seed)
  self.tags['arrangement']+=1
  origin=point(loc,0.,scale*.841,0.)
  pink=(.988,.518,.549)
  petal=rng.choice([(.892,.19,.179),(.955,.862,.625),(.918,.816,.848),pink,(.934,.766,.361)])
  if '瀟湘' in place:petal=(.934,.972,.968)
  if '怡紅' in place:petal=pink
  colors=[HERB,(.244,.481,.303),(.399,.581,.259),(.516,.649,.319),(.217,.506,.305)]
  spread=rng.uniform(0,tau)
  nstem=rng.choice([3,3,4])
  bamboo=('瀟湘' in place)
  for j in range(nstem):
   yaw=spread+tau*j/nstem+rng.uniform(-.34,.34)
   ht=rng.uniform(.616,.81)*scale*(1.-.112*j)
   ext=(.18 if j==0 else rng.uniform(.256,.34))*scale
   path=[]
   for k in range(8):
    t=k/7
    th=yaw+.183*math.sin(k*1.316)
    d=(.037+.963*t**1.43)*ext
    path.append(point(origin,cos(th)*d,ht*t,sin(th)*d))
   self.linework(path,[scale*(.009-.000903*k) for k in range(8)],12,(.619,.526,.292),6)
   for k in range(2,8):
    base=path[k]
    th=yaw+(1.3 if k%2 else -1.4)+rng.uniform(-.67,.67)
    rad=rng.uniform(.086,.157)*scale
    tip=point(base,rad*cos(th),rng.uniform(-.04,.075)*scale,rad*sin(th))
    self.leaf(base,tip,scale*(.012 if bamboo else .026),rng.choice(colors),.024*scale,k==4)
    if bamboo:
     self.leaf(base,point(tip,.076*cos(th+.82),.029,.059*sin(th+.99)),.013*scale,rng.choice(colors),.031*scale)
   for k in ((7,) if bamboo else (4,6,7)):
    th=yaw+(1.45 if k==6 else -1.29)
    r=0. if k==7 else scale*rng.uniform(.059,.12)
    root=path[k]
    bloom=point(root,r*math.cos(th),r*.535,r*math.sin(th))
    if r:self.rod(root,bloom,.0036*scale,13,ROOT,5,.002*scale)
    normal=unit((cos(th),rng.uniform(.27,1.4),sin(th)))
    width=rng.uniform(.025,.062)*scale
    self.flower(bloom,normal,width,petal,5)
    if not bamboo and width>.043:
     self.flower(add(bloom,mul(normal,.104*width)),normal,width*.72,tuple(.24+.76*t for t in petal),6)


def placements(project):
 src=project/'Utilities'/'RubyWorld'/'Source'
 content=project/'Content'/'Honglou'/'Data'
 g=json.loads((content/'garden.json').read_bytes())
 records=json.loads((src/'world.json').read_bytes())['records']
 b=(content/'World.rbi').read_bytes()
 sig,ver,cell,nmodels,nrecords,ntiles,nbytes=struct.unpack_from('<4s6I',b)
 check(sig==b'RBI5' and ver==2 and len(records)==nrecords and nmodels==len(g['models']),'stale RBI')
 check(zlib.crc32(b[:-4])==struct.unpack_from('<I',b,len(b)-4)[0],'RBI checksum')
 start=28+8*nrecords
 pos=start+TILE.size*ntiles
 check(pos+nbytes+4==len(b),'RBI data extent')
 check(g['models'][22]=='floor_vase','vase key')
 for off in range(start,pos,TILE.size):
  x,z,lod,first,total,address,length,groups,_=TILE.unpack_from(b,off)
  if lod!=0:continue
  origin=((x+.5)*cell,0.,(z+.5)*cell)
  shell=[i for i in range(first,first+total) if records[i]['key'].endswith('_shell') and records[i]['mask']&1]
  p=pos+address
  for _ in range(groups):
   idx,n=struct.unpack_from('<II',b,p);p+=8
   if idx!=22:p+=n*POSE.size;continue
   for j in range(n):
    pose=POSE.unpack_from(b,p);p+=POSE.size
    where=xyz(origin,pose)
    for k,r in enumerate(g['rooms']):
     if abs(where[1]-r['h'])>.29:continue
     if abs(r['x']-where[0])>r['w']+r['d'] or abs(r['z']-where[2])>r['w']+r['d']:continue
     a=local(r,where)
     if abs(a[0])<r['w']*.5 and abs(a[2])<r['d']*.5:
      yield k+1292,shell,r,sub(where,origin),pose[7:],min(r['w']*.5-abs(a[0]),r['d']*.5-abs(a[2]))
      break
  check(p==pos+address+length,'RBI block')


def prepare(project):
 global REPORT
 PLANS.clear()
 rooms=Counter();places=Counter()
 for k,shell,room,loc,scale,gap in placements(project):
  if not shell or len(shell)!=1 or gap<.358*scale[-1]:continue
  if any(w in room['building'] for w in ('蘅蕪','獄','殮','荒','刑','靈堂')):continue
  if room['style'] not in ('bed_lin','study_lin','hong','empty','hall_ding','art','master','music','guestroom','study','scholar','rich','bed','library') and k%7:continue
  if rooms[k] and room['style'] not in ('hall_ding','hong','rich'):continue
  if k>=1570 and room['style'] not in ('bed_lin','study_lin','hong','hall_ding','rich') and k%3:continue
  size=min(scale[2],gap/.51)
  check(.45<=size<=1.35,('scale',k,size))
  # Normalise the horizontal timbre without lowering the stems into the neck.
  pos=point(loc,0.,.841*(scale[2]-size),0.)
  PLANS[shell[0]].append((pos,size,17171*k+158*rooms[k],room['building']))
  rooms[k]+=1;places[room['building']]+=1
 REPORT={'locations':places,'rooms':rooms,'assets':{},'tags':Counter()}
 print('Inlay: ',sum(rooms.values()),'arrangements in',len(rooms),'rooms /',len(PLANS),'shells',flush=True)
def vertex_table(detail):
 if not detail.vertices:return b'',np.zeros((0,3),np.uint32)
 out=bytearray()
 for (x,y,z),(u,v,w),uv,key,c,fx in detail.vertices:
  out.extend(VERT.pack(-z*100,x*100,y*100,-w,u,v,*uv,key,fx,*c,1.))
 data=np.frombuffer(out,'<f4').reshape(-1,14)
 inds=np.asarray(detail.triangles,'<u4')
 p=data[inds,0:3].astype('f8')
 normals=data[inds,3:6]
 cross=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
 area=(cross**2).sum(1)
 check(np.isfinite(data).all() and area.min()>1.e-14,('collapsed fitting',area.min()))
 # UE uses X=-south so the normal is reversed relative to the cross product.
 alignment=(cross*normals[:,0]).sum(1)
 check(alignment.max()<1.e-4,('fitting winding',alignment.max()))
 check(len(np.unique(inds))==len(data),'unreferenced vertex')
 return out,inds

BEDS=set(range(36,49))
INDOOR=BEDS|set(range(49,80))|{7803,32,22,2535,2536,2537,2538,2539,2547,2548}
def pattern(i,a,t):
 # Select entire faces to avoid interpolated keys at adjoining glaze or fabric borders.
 key=a[:,8].round().astype(np.int32)
 x,y,z=a[:,1]*.01,a[:,2]*.01,-a[:,0]*.01
 def assign(condition,fx):
  # Include a whole connected component even when a scallop straddles the
  # y selection plane on one face. Each triangle must read exactly one fx ID.
  which=condition.copy()
  while True:
   partial=which[t]
   mixed=t[partial.any(1)&~partial.all(1)]
   if not len(mixed):break
   which[mixed]=True
  a[which,9]=float(fx)
 if i in BEDS:
  assign((key==28)&(y>.80),35 if i>=46 or i==40 else 32 if i not in (36,39,42) else 31)
  assign((key==28)&(y<.86),32 if i<46 else 35)
  assign((key==13)|(key==12),36 if i<46 else 0)
 if i in (22,32,51,52,57,58,60,62,66,69,71,72):
  assign(key==64,33)
 if i in (59,61,70):assign((key==32)|(key==64),37)
 if 49<=i<=79:
  assign((key==11)|(key==12)|(key==13),36)
  if i in (61,62,65,66,73,74,75,76):assign(key==28,32)
 if i==7803:
  # Old fired-clay glaze on the existing offering, never on the architecture.
  assign((abs(x-3.)<.86)&(abs(z-5.)<.86)&(y>.82)&(y<3.08)&((key==37)|(key==35)|(key==13)|(key==17)),38)
 if i in (2535,2536,2538):
  assign(key==32,33)
  if i==2536:assign(((key==32)|(key==9)|(key==64))&(x<-.064),37)
  assign((key==13)|(key==14),36)
 if i in (2537,2539):
  assign(key==28,31 if i==2537 else 32)
  assign((key==13)|(key==12),36)

def patch(id,record,raw):
 if id not in INDOOR and id not in PLANS:return raw
 mesh=Details()
 if id==7803:
  check(record['key']=='tile_1_-18_2_shell','shrine key')
  sanctum(mesh)
 if 49<=id<=79:fittings(mesh,id)
 if id in BEDS:
  check(record['key'].startswith('room_bed_'),'bed key')
  mesh.fourpost(id)
 if id in (2547,2548):
  check(record['key']==('rn_kang_blue' if id==2548 else 'rn_kang_red'),'kang key')
  mesh.kang(id)
 if id in PLANS:
  check(record['key'].endswith('_shell'),'shell key')
  for args in PLANS[id]:mesh.sprig(*args)
 v,indices=vertex_table(mesh)
 out=bytearray(raw[:4]);hits=0;ntags=0
 for mode,n,count,offset,first,tri,end in parts(raw):
  if mode!=0:
   out.extend(raw[offset:end]);continue
  a=np.frombuffer(raw,'<f4',14*n,first).reshape(n,14).copy()
  t=np.frombuffer(raw,'<u4',count,tri).reshape(-1,3)
  if id in INDOOR:
   before=a[:,9].copy();pattern(id,a,t);ntags+=int(np.count_nonzero(a[:,9]!=before))
   check(np.all(np.ptp(a[t,9],axis=1)<.01),('mixed tags',id))
  out.extend(FACE.pack(0,n+len(mesh.vertices),count+indices.size))
  out.extend(a.tobytes());out.extend(v);out.extend(raw[tri:end]);out.extend((indices+n).astype('<u4',copy=False).tobytes());hits+=1
 check(hits==1,('solid slot missing',id))
 REPORT['assets'][id]={'key':record['key'],'vertices':len(mesh.vertices),'triangles':len(mesh.triangles),'fabrics_glaze_wood':ntags}
 REPORT['tags'].update(mesh.tags)
 return bytes(out)


def sanctum(M):
 # Ch.39. An aged shrine in Granny Liu's improvised tale. Only its surrounding
 # furnishings are added. The previously authored votive object is left intact.
 O=(3.,.37,5.)  # block (1,-18), centre of the existing base in local metres
 def P(x,y,z):return point(O,x,y,z)
 def beam(x,y,z,w,h,d,m=13,c=ROOT,fx=0):M.box(P(x,y,z),(w,h,d),m,c,.563,fx)
 def iron(p,q,r,c=ANTIQUE):M.rod(P(*p),P(*q),r,31,c,8)
 M.tags['votive enclosure']+=1
 dust=(.551,.534,.445);cord=(.313,.19,.123)
 red=(.532,.196,.113);ochre=(.721,.484,.213)
 bronze=(.567,.633,.471);ash=(.546,.505,.416)
 # A weathered raised canopy with canted timber lintels and carved ends.
 for sign in (-1,1):
  for z in (-.57,.594):
   x=sign*.618
   beam(x,.312,z,.129,.322,.121,18,dust)
   beam(x,1.664,z,.0914,2.471,.0914,13,red)
   for h in (.501,2.482,2.781):
    beam(x,h,z,.125,.071,.127,31,bronze)
    beam(x,h+.051,z,.113,.015,.116,13,dust)
  for z in (.578,-.57):
   for a in range(3):
    beam(sign*(.603-.043*a),2.488+.068*a,z,.178+.083*a,.062,.151,12,dust)
    beam(sign*(.603-.043*a),2.518+.068*a,z,.188+.086*a,.014,.16,13,red)
  for j in range(3):
   beam(sign*(.642+.018*j),2.828+.073*j,.0,.123,.061,1.313+.102*j,13,dust)
  M.tassel(P(sign*.588,2.579,.714),red)
  beam(.622*sign,.594,0,.056,.137,1.14,13,dust)
 for j in range(4):
  beam(.0,2.781+.068*j,0.,1.368+.094*j,.057,1.313+.081*j,12 if j%2 else 13,dust if j%2==0 else red)
  beam(.0,2.806+.068*j,.0,1.391+.091*j,.014,1.331+.081*j,31,bronze)
 for y in (.492,.566,2.648):
  beam(.0,y,.608,1.261,.076,.095,12,dust)
  beam(.0,y+.011,.658,1.252,.009,.009,31,bronze)
 # Closely spaced split bamboo strips on cords, with a few missing slats.
 for i in range(78):
  if i in (48,54,57,68,71):continue
  y=2.669-.0266*i
  c=(.668+.094*sin(144.*i),.584+.077*cos(19.*i),.44)
  lo=-.572
  if i>64 and i%5==0:lo=-.18
  a=P(lo,y,.642);b=P(.566,y-.003-.008*math.sin(i*.774),.643)
  M.rod(a,b,.0098,12,c,6)
 for i in range(-3,4):
  iron((i*.172,.57,.655),(i*.172,2.708,.655),.0033,cord)
  M.rod(P(i*.172,.566,.651),P(i*.172,.504,.651),.007,31,bronze,7,.013)
 for i in range(-2,3):
  M.badge(*P(i*.244,2.737,.676),.054,bronze,red,6)
 # A folded valance over the blind. A deep hem and twin hand-sewn borders.
 prev=None
 for i in range(61):
  x=(i/60.-.5)*1.389
  z=.723+.027*math.sin(x*45.)+.013*math.cos(x*18.)
  y=2.56-.093*abs(math.cos(x*7.154))+.037*sin(x*29.)
  row=[P(x,y,z),P(x,y+.016,z),P(x,y+.027,z),P(x,2.81,.664)]
  if prev:
   for j in range(3):
    M.face((prev[j],row[j],row[j+1],prev[j+1]),FWD,28,ochre if j==1 else red,.41,35)
  prev=row
 # Offerings sit on a narrow shelf over the existing stone footing.
 beam(0.,.752,.703,1.312,.055,.224,13,dust)
 beam(0.,.684,.756,1.229,.077,.034,12,dust)
 for s in (-1,1):
  for j in range(3):beam(s*(.51-.041*j),.617+.04*j,.713,.066+.038*j,.041,.116,13,dust)
  x=s*.479
  M.rod(P(x,.781,.713),P(x,.818,.713),.082,31,bronze,16,.061)
  M.rod(P(x,.818,.713),P(x,.931,.713),.019,31,bronze,11,.024)
  M.rod(P(x,.931,.713),P(x,.956,.713),.031,31,bronze,13,.072)
  M.rod(P(x,.956,.713),P(x,1.063+.043*s,.713),.037,28,red,12,.031)
  M.rod(P(x,1.058+.043*s,.713),P(x+.004,1.087+.043*s,.713),.0036,13,cord,5)
 M.cushion(P(0.,.863,.724),(.154,.083,.085),31,bronze,0,1.,19,10)
 M.rod(P(0.,.899,.724),P(0.,.919,.724),.081,31,bronze,23,.086)
 M.rod(P(0.,.92,.724),P(0.,.93,.724),.074,18,ash,16)
 for i in range(5):
  M.rod(P((i-2)*.022,.92,.724),P((i-2)*.033,1.018+.074*sin(23.*i),.73),.0034,12,dust,5)

def fittings(M,i):
 # Beading and openwork brackets stay within the leg and cornice widths.
 full=i<=52 or i in (57,58,60,61,62,65,69,72,73,77,79)
 tone=ANTIQUE if full else (.616,.522,.417)
 wood=13 if i%3 else 12
 if 49<=i<=60:
  M.tags['shelf edging']+=1
  w,h,d=(.82,2.22,.21) if i<=56 else (.78,2.12,.22)
  for sign in (-1,1):
   x=sign*(w-.035)
   for y in (.104,h-.133):
    M.box((x,y,d-.049),(.066,.113,.104),31,tone)
    M.box((x,y,d+.005),(.023,.058,.011),13,ROOT)
    if full:M.rod((x,y,d+.009),(x,y,d+.019),.009,30,ANTIQUE,6)
  M.box((0.,h-.057,d-.029),(w*2-.131,.041,.061),wood,ROOT)
  for dh in (-.016,.016):M.box((0.,h-.057+dh,d+.003),(w*2-.134,.005,.006),31,tone)
  if full:
   for j in range(7):
    x=(j-3)*.148
    knots=[(x+.062*cos(tau*k/12),h-.057+.015*sin(2*tau*k/12),d+.005)for k in range(13)]
    M.linework(knots,.0033,31,ANTIQUE,4)
 if 61<=i<=72:
  if i in (67,68):return
  M.tags['apron fitting']+=1
  w,h,d=(.85,.84,.389)if i<=68 else(.525,.569,.309)
  y=h-.174 if i<=68 else h-.162
  z=.308 if i<=68 else .237
  for side in (-1,1):
   x=side*(.768 if i<=68 else .452)
   for j in range(3):
    M.box((x-side*(.034+.031*j),y-.078+.026*j,z),(.041+.015*j,.043,.026),wood,ROOT)
   # An ogee with a small bronze bead at its return.
   pts=[]
   for j in range(25):
    k=j/24.
    pts.append((x-side*(.044+.225*k),y-.106+.128*(1.-(1.-k)**3)-.031*sin(k*pi*2.)**2,z+.011))
   M.linework(pts,.009 if full else .0078,wood,(.871,.688,.524),6)
   if full:
    M.rod((x-side*.087,y-.054,z-.006),(x-side*.087,y-.054,z+.026),.014,31,tone,8)
   for g in (.033,h-.127):
    M.box((x,g,z+.002),(.066,.016,.073),31,tone)
 if 77<=i<=79:
  M.tags['cabinet']+=1
  for side in (-1,1):
   for h in (.682,1.974):
    x=side*.643
    M.box((x,h,.269),(.163,.071,.029),31,tone)
    for s in (-1,1):
     M.rod((x+.058*s,h,.278),(x+.058*s,h,.301),.011,30,tone,7)
   # A silk pull at each drop handle.
   M.tassel((side*.089,1.244,.347),TINT[(i+1)%10],6)

