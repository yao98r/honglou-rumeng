"""Second-unit camera plan for restored rooms and the first-unit occlusions.
Same place, time and season as the established lens. Z in the local authoring frame is south.
A positive camera yaw faces east. The back distance is shortened in the live world by
navigation, door and floor visibility checks, so a proposed offset cannot cross a door.
"""
from castbook import *
import math,collections,struct,sys,re
from pathlib import Path
sys.path.insert(0,str(UE/'Utilities/RubyQin'))
import ruby_qin as q
from math import sin,cos,radians,degrees,atan2,hypot,floor
def read(path):return json.loads(path.read_bytes())
PLAN=UE/'Utilities/RubyFilm'
Q=ROOT/'qa'
shots=read(PLAN/'Lenses.json')['shots']
orig={x[0]:x for x in shots}
g=read(SRC/'garden.json')
rooms=g['rooms'];data=g['places']+rooms
by=collections.defaultdict(list)
for v in shots:by[v[1]].append(v)
qset=read(ROOT/'locations.json')
priority=collections.Counter(z for k in qset.values()for z in [k['cover'],*k['inside']])
reports={v['id']:v for p in Q.glob('footage-*.json')for v in read(p)}
def props():
 points=collections.defaultdict(list)
 nearby=collections.defaultdict(list)
 for i,v in by.items():
  if i<1292:continue
  r=data[i]
  for x in range(floor(r['x']/32.)-1,floor(r['x']/32.)+2):
   for z in range(floor(r['z']/32.)-1,floor(r['z']/32.)+2):nearby[x,z].append(i)
 b=(SRC/'World.rbi').read_bytes()
 sig,ver,cell,nmodels,nrecords,ntiles,nbytes=struct.unpack_from('<4s6I',b)
 start=28+nrecords*8;pos=start+q.TILE.size*ntiles
 for offset in range(start,pos,q.TILE.size):
  x,z,lod,first,total,address,length,groups,_=q.TILE.unpack_from(b,offset)
  if (x,z)not in nearby or lod>2:continue
  origin=((x+.5)*cell,0.,(z+.5)*cell)
  p=pos+address
  for _ in range(groups):
   model,count=struct.unpack_from('<II',b,p);p+=8
   if model>=2611 or 80<=model<2210 or model in (23,33,34,35):p+=count*q.POSE.size;continue
   for j in range(count):
    pose=q.POSE.unpack_from(b,p);p+=q.POSE.size
    loc=q.xyz(origin,pose)
    for i in nearby[x,z]:
     r=data[i]
     if not -.11<=loc[1]-r['h']<=1.56:continue
     a=q.local(r,loc)
     if abs(a[0])<r['w']*.49 and abs(a[2])<r['d']*.49:
      points[i].append((model,g['models'][model],round(a[0],3),round(a[2],3)))
 return points
furniture=props()
case={
 1237:[[18,67,112,58,-4,5],[0,75,134,43,-6,0]],
 1240:[[0,67,119,98,-5,0],[-24,69,131,57,-4,-15]],
 3266:[[14,65,123,102,-4,12],[164,72,124,36,-5,171]],
 3267:[[22,75,111,101,-4,13],[-13,62,145,115,-7,-11]],
 592:[[0,74,121,18,-6,0],[-91,65,128,76,-3,-86],[165,61,113,117,-5,171]],
 766:[[-11,75,121,42,-3,-17],[99,62,165,97,-5,93]],
 2317:[[129,70,117,119,-3,147],[175,64,137,94,-7,168]],
 2717:[[139,65,125,89,-5,154],[-86,62,118,139,-4,-79]],
 275:[[0,87,148,92,17,0],[16,90,133,131,18,7],[-17,79,151,114,20,-7]],
 56:[[8,68,124,57,2,2],[-23,63,141,64,1,-18]],
 67:[[81,73,126,36,-4,83],[-74,67,135,114,0,-81],[161,71,129,67,3,156]],
 71:[[-18,73,119,139,-4,-13],[41,70,123,48,-3,35]],
 254:[[-52,68,124,70,-1,-43],[58,76,135,71,-4,65]],
 578:[[85,70,148,114,-4,93],[-64,66,141,197,0,-73],[151,62,157,149,-5,123]],
 230:[[0,64,113,117,-20,4],[23,74,126,58,-13,17]],
 231:[[-33,64,117,78,-11,-19],[115,74,113,81,-11,132],[3,68,107,142,-5,1]],
 238:[[0,72,113,451,8,0],[13,64,127,379,8,7],[-18,71,140,251,10,-11]],
 54:[(0,71,152,335,3,0),(-17,72,137,245,4,-11),(22,64,159,217,3,13)],
 66:[(2,68,139,202,5,0),(17,59,128,247,4,11),(-12,67,144,161,5,-9)],
 73:[(0,69,124,109,-1,0),(-16,64,135,158,-3,-22)],
 76:[(0,68,123,157,1,0),(22,74,146,252,0,19),(-17,66,128,77,3,-14),(155,69,139,132,1,161)],
 79:[(128,67,131,110,-1,153),(13,63,147,115,-3,7)],
 167:[(-11,68,155,552,6,-6),(19,64,165,512,7,14)],
 245:[(6,66,147,94,1,3),(-17,61,164,159,1,-26)],
 # Tilt of path, horizontal field, height in centimetres, backward offset, pitch, aim.
 1:[(0,67,147,55,3,4),(-31,62,172,113,1,-24),(24,71,182,128,2,16)],
 202:[(2,71,144,48,0,1),(-38,61,131,71,-3,-22),(13,64,167,112,-5,22)],
 206:[(78,67,133,89,2,94),(-76,71,149,65,1,-84),(164,68,169,58,1,168)],
 381:[(0,71,156,128,5,0),(-15,74,128,189,6,-8),(27,65,169,118,2,19)],
 392:[(14,62,161,445,4,8),(-22,65,132,371,5,-13),(0,68,154,265,3,0)],
 1197:[(-71,77,175,118,7,-99),(36,64,169,107,4,27),(167,68,138,109,8,177)],
 2701:[(-22,76,153,122,-2,-15),(6,59,129,135,2,1)],
 1496:[(46,68,141,114,1,51),(-123,68,137,116,4,-113)],
 1364:[(-49,65,132,83,-9,-38),(27,67,131,98,-7,-23),(-36,55,105,72,-4,-34)],
 1306:[(-31,64,143,104,-5,-33),(11,64,127,124,-5,-21),(167,60,126,83,-5,175),(-8,56,111,109,-1,-25),(23,57,149,46,-13,43)],
 1307:[(-21,61,116,93,-5,-8),(32,67,137,123,-5,23),(15,55,91,85,1,4)],
 1308:[(162,52,123,103,-6,171),(-13,65,159,144,-7,-12),(191,65,111,96,-6,201),(32,55,132,91,-2,14)],
 1311:[(14,59,142,77,-5,8),(183,62,133,113,-3,187),(-31,58,151,152,-5,-19),(24,48,124,161,1,23)],
 1312:[(0,60,121,109,-5,-4),(-21,63,142,147,-5,-12),(173,71,139,103,-13,171)],
 1313:[(-18,66,146,126,-2,-14),(22,63,125,81,-4,14),(1,59,111,65,0,-3)],
 1315:[(-26,67,136,97,-3,-14),(21,59,147,111,-5,5),(189,63,122,111,-5,191),(8,54,111,76,0,-1)],
 1421:[(-13,64,126,83,-8,-9),(26,69,137,119,-4,17)],
 1474:[(22,63,111,82,0,11),(-26,59,141,105,-4,-13),(181,61,142,66,-5,189)],
 1475:[(-28,65,132,132,-3,-13),(26,61,143,110,-5,3),(8,56,119,107,0,0)],
 1476:[(-25,58,114,95,-2,-9),(12,64,135,110,-5,9),(34,62,155,54,-9,2),(-8,52,98,106,-2,-3)],
 1478:[(-9,55,128,111,-2,-8),(19,68,147,94,-5,12),(187,64,121,88,-2,188)],
 1500:[(192,60,110,131,-4,184),(147,62,126,102,-5,161),(178,61,97,84,-3,172)],
 1501:[(-31,60,138,147,-2,-13),(22,68,114,116,0,3),(9,59,135,69,-5,0)],
 1502:[(-16,64,129,119,-6,-6),(24,63,147,97,-8,15),(19,55,108,63,-3,5)],
 1512:[(-22,69,123,153,-6,-24),(8,64,152,146,-11,-13)],
 1553:[(-27,54,114,90,2,-32),(28,65,127,129,-5,-8),(198,63,121,106,-4,187)],
 1554:[(17,62,121,101,-2,5),(-23,67,145,124,-3,-15),(-11,53,105,85,2,-3)],
 1555:[(155,65,127,131,-8,161),(202,70,137,122,-6,193),(178,62,111,105,-4,178)],
 1588:[(-26,59,135,103,-7,-13),(23,61,128,151,-4,4)],
}


def target(s,i):
 # Use the visible centre of the existing arrangement, avoiding doors behind the actor.
 ident=s[1]
 r=data[ident]
 def score(t):
  m,k,x,z=t
  if 'couch'in k or 'honors'in k or 'kang'in k or 'altar'in k or 'buddha'in k or 'clerk'in k or 'throne'in k:return 11
  if 'tea'in k or 'desk'in k or 'room_bed'in k or 'dining'in k or 'stove'in k or 'room_books'in k:return 10
  if 'room_dresser'in k or 'room_shelf'in k or k in ('bed','table','dining','counter'):return 8
  if 'wardrobe'in k or 'chest'in k or 'chair'in k or k.startswith('rn_'):return 7
  if k in ('jar','stool','books','floor_vase','stove','barrel'):return 3
  return -1
 ranked=sorted([t for t in furniture[ident] if score(t)>0 and hypot(t[2],t[3])>.65],key=lambda t:(-score(t),abs(t[2])*.89-.12*t[3]))
 if not ranked:return None
 if i%4==3:
  opposite=[t for t in ranked[1:]if score(t)>=7 and t[3]*ranked[0][3]<-.15]
  if opposite:ranked=opposite
 m,k,x,z=ranked[0]
 if 'target' in r:
  dx,_,dz=q.local(r,r['target']);x-=dx;z-=dz
 if hypot(x,z)<.97:return None
 height=112
 if m in(1,2,7)or'desk'in k or'tea'in k:height=94
 if 'bed'in k or 'wardrobe'in k:height=124
 # Bias toward the joint centre where the furniture appears as a matched pair.
 if (abs(x)>.76 and abs(z)>1.8 and any(abs(t[2]+x)<.22 and abs(t[3]-z)<.27 and score(t)>6 for t in ranked[1:])):x*=.227
 return x,z,height

def decide(v,idx):
 site=v[1];r=data[site];t=target(v,idx)if site>=1292 else None
 if site in case:return case[site][idx%len(case[site])]
 if site<1292:
  return [(-19,67,135,161,4,-11),(17,63,164,173,2,12),(0,72,128,75,2,-3)][idx%3]
 # Respect original framing in rooms with built-in furniture.
 if not t:
  if r['style']in('music','plain_desk'):return [(-13,61,137,107,-7,-13),(15,63,127,111,-4,12)][idx%2]
  return (v[4],v[5]+2,125+4*(idx%5),131,-4,v[4]*.81)
 tx,tz,height=t
 direction=degrees(atan2(tx,-tz));side=[-22,19,8,-13,29,-7][idx%6]
 tilt=direction+side
 eye=[128,146,112,134,149,119][idx%6] if height>99 else [121,132,98,123,134,112][idx%6]
 back=[115,132,92,71,106,104][idx%6]
 fov=[64,66,55,61,63,54][idx%6]
 east=tx+sin(radians(tilt))*(back-17)*.01
 south=tz-cos(radians(tilt))*(back-17)*.01
 look=degrees(atan2(east,-south))
 pitch=max(-13,min(3,degrees(atan2(height-eye,100*hypot(east,south)))))
 return tuple(round(j,2) for j in (tilt,fov,eye,back,pitch,look))
def angle(v,idx,run):
 option=v.copy()
 option[0]+=f'-r{run}a{idx}'
 a=decide(v,idx)
 option[4:6]=a[:2];option.extend(a[2:])
 return option
def write(run,values):
 items=[v[0]for v in values]
 assert len(set(items))==len(values)
 out=PLAN/f'scenery-{run:03}.json'
 save(out,dict(shots=values))
 print(run,len(values),'at',out.name)
def first():
 refs=['i1364-h3-w2-p0','i1554-h1-w1-p1','i1554-h3-w2-p1','i1306-h1-w2-p0','i1306-h3-w2-p0','i1308-h1-w0-p1','i1315-h1-w0-p0','i1475-h3-w2-p1','i1476-h1-w0-p1','i1502-h1-w1-p0','i1500-h0-w0-p0','i1555-h3-w1-p0','i1421-h3-w2-p1','i1588-h3-w2-p1','i2701-h1-w2-p0','i1512-h3-w2-p1','s0381-h3-w2','s0392-h3-w1','s0206-h0-w1','s0202-h3-w2','s0001-h1-w0','s1197-h3-w0','s0304-h3-w2','s0306-h3-w2','i1496-h3-w2-p1','s1172-h3-w2','s0054-h3-w2','s0066-h1-w2','s0073-h1-w2','s0076-h3-w2','s0079-h1-w4','s0167-h3-w2','s0245-h0-w3','s0578-h3-w2','s0230-h1-w3','s0231-h1-w3','s0238-h1-w2','s0275-h3-w2','s0056-h0-w2','s0067-h1-w4','s0071-h1-w1','s0254-h3-w2']
 refs.extend(['s0592-h3-w2','s0766-h1-w1','i2317-h0-w1-p0','i2717-h2-w2-p0'])
 refs.extend(['s1237-h1-w0','s1240-h1-w0','i3266-h3-w2-p1','i3267-h3-w2-p0'])
 options=[]
 for j,key in enumerate(refs):
  i=int(key[1:5])
  if key not in orig:
   lst=by[i];hour=int(key.split('-h')[1][0]);key=next((q[0]for q in lst if q[2]==hour),lst[0][0])
  s=orig[key]
  count=1 if i not in (1,206,202,1237,1240,3266,3267,592,766,2317,2717,275,56,67,71,254,578,230,231,238,381,1197,392,2701,54,66,73,76,79,167,245) else len(case[i])
  for w in range(count):
   options.append(angle(s,1 if j in (2,4,13)else w,4))
 write(4,options)
if __name__=='__main__':
 if len(sys.argv)<2 or sys.argv[1]=='first':first()


PICK=ROOT/'retakes.json'
def variants(run):
 path=PLAN/f'scenery-{run:03}.json'
 return read(path)['shots']if path.is_file()else[]
def nightQuality(source):
 s=reports.get(source,{})
 return 'problem' in s or s.get('mean',254)<23 or s.get('dark',0)>.387
def prioritise(i):
 if i>=1292:return 1
 return 2 if i in (1,54,66,73,76,79,167,202,206,245,381,392,1197,304,306)else 3
def setup(run=5,force=False):
 # Revisit altered interiors and persistent underexposure. Leave the first chapter's
 # already exposed/approved film separate from this edit. Do not change existing picks mid-run.
 active=read(PICK)if PICK.is_file()else{}
 choices=collections.defaultdict(list)
 for k,s in enumerate(variants(4)):choices[s[0].split('-r')[0]].append((k,s))
 exclusions=set(s[0] for s in shots[:14])
 selected=[]
 used=collections.Counter()
 details=collections.Counter()
 for seq,v in enumerate(shots):
  stem,place,h,climate,*tail=v
  selectedBefore=stem in active
  if (stem in exclusions or selectedBefore) and not force:continue
  tag=''
  if place>=1292:tag='room'
  elif nightQuality(stem) or place in (1,54,66,1237,1240,3266,3267,592,766,2317,2717,275,56,67,71,254,578,230,231,238,73,76,79,167,202,206,245,381,392,304,306):tag='outside'
  elif place in (43,45,48,60,62,72,75,172,175,188,304,305,312,371,487,490,506):tag='house'
  else:continue
  if tag=='outside'and place not in case and place not in (304,306,1172):continue
  placeChoices=[alt for key in choices if int(key[1:5])==place for _,alt in choices[key] if active.get(key,'').endswith(alt[0]+'.mp4')]
  index=used[place]
  if stem.endswith('-p1')and index==0:index=1
  # Aim flag p0 and p1 into different parts of the same room, if available.
  for _ in range(6):
   cv=angle(v,index,run)
   recorded=set()
   for old in selected[-8:]:
    if old[1]==place and old[2]==h and old[3]==climate:recorded.add(tuple(old[4:6]+old[8:]))
   if tuple(cv[4:6]+cv[8:])not in recorded:break
   index+=1
  if tag=='outside' and placeChoices:
   ref=placeChoices[(h+climate+used[place])%len(placeChoices)]
   cv[4:6]=ref[4:6];cv[8:]=ref[8:]
  if tag=='house':cv[4:6]=[v[4]*1.516,63.];cv[8:]=[141,117,-4.,v[4]*.993]
  used[place]=index+1
  details[tag]+=1
  selected.append(cv)
 print('SECOND UNIT',details,len(used),'sites',sum(priority[v[0].split('-r')[0]]for v in selected),'scene references',flush=True)
 write(run,selected)
def alternates(run,rows):
 opts=[]
 for stem,choices in rows.items():
  for j,cam in enumerate(choices):
   a=orig[stem].copy()
   a[0]+=f'-r{run}a{j}';a[4:6]=cam[:2];a.extend(cam[2:])
   opts.append(a)
 write(run,opts)
if __name__=='__main__' and len(sys.argv)>1 and sys.argv[1]=='setup':setup(int(sys.argv[2])if len(sys.argv)>2 else 5)

