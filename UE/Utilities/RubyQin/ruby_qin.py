"""Surgical World.rbg repair for the 46 music rooms. No file writes.
Input and output are decompressed asset payloads, without the 24-byte record.
Public API: prepare(UE_project_path), patch(asset_id, record, raw_bytes).
Positions in the authoring helpers are east/up/south, metres. The output is UE cm.
"""
from pathlib import Path
from math import sin,cos,pi,sqrt,atan2,hypot
from collections import defaultdict
import struct, json, zlib

U32=struct.Struct('<I')
VERT=struct.Struct('<14f')
FACE=struct.Struct('<III')
HEADER=struct.Struct('<6I')
TILE=struct.Struct('<iiiIIIIII')
POSE=struct.Struct('<10f')
PLANS={}
ROOMS=[]
RECORDS=[]
placements=[]
REPORT=[]

def check(test,detail):
    if not test: raise ValueError('RubyQin: '+str(detail))

def parts(raw):
    offset=4
    for _ in range(U32.unpack_from(raw,0)[0]):
        mode,n,count=FACE.unpack_from(raw,offset)
        first=offset+12
        tri=first+n*VERT.size
        end=tri+4*count
        yield mode,n,count,offset,first,tri,end
        offset=end
    check(offset==len(raw),'invalid asset size')

def world(r,x,y,z):
    a,b=cos(r['r']),sin(r['r'])
    return (r['x']+x*a+z*b,r['h']+y,r['z']-x*b+z*a)

def local(r,p):
    a,b=cos(r['r']),sin(r['r'])
    x,y,z=p[0]-r['x'],p[1]-r['h'],p[2]-r['z']
    return (x*a-z*b,y,x*b+z*a)

def xyz(origin,p):
    return (origin[0]+p[1]*.01,p[2]*.01,origin[2]-p[0]*.01)

def read_index(project):
    src=project/'Utilities'/'RubyWorld'/'Source'
    content=project/'Content'/'Honglou'/'Data'
    data=json.loads((content/'garden.json').read_bytes())
    records=json.loads((src/'world.json').read_bytes())['records']
    rbi=(content/'World.rbi').read_bytes()
    sig,ver,cell,nmodels,nrecords,ntiles,nbytes=struct.unpack_from('<4s6I',rbi)
    check(sig==b'RBI5' and ver==2 and nrecords==len(records),'mismatched RBI')
    check(nmodels==len(data['models']) and cell==data['cell'],'mismatched grid')
    check(zlib.crc32(rbi[:-4])==U32.unpack_from(rbi,len(rbi)-4)[0],'bad RBI crc')
    start=28+nrecords*8
    pos=start+TILE.size*ntiles
    check(pos+nbytes+4==len(rbi),'RBI extent')
    rooms=[dict(r,room_id=i) for i,r in enumerate(data['rooms']) if r['style']=='music']
    check(len(rooms)==46,'expected 46 music rooms')
    candidates={}
    placed=[]
    for offset in range(start,pos,TILE.size):
        x,z,lod,first,total,address,length,groups,_=TILE.unpack_from(rbi,offset)
        origin=((x+.5)*cell,0.,(z+.5)*cell)
        nearby=[r for r in rooms if abs(r['x']-origin[0])<cell*.5+16. and abs(r['z']-origin[2])<cell*.5+16.]
        if not nearby:continue
        if lod==0:
            for i in range(first,first+total):
                if records[i]['key'].endswith('_shell') and records[i]['mask']&1:
                    candidates[i]=(origin,nearby)
        p=pos+address
        for _ in range(groups):
            model,n=struct.unpack_from('<II',rbi,p);p+=8
            key=data['models'][model]
            for j in range(n):
                pose=POSE.unpack_from(rbi,p);p+=POSE.size
                loc=xyz(origin,pose)
                for room in nearby:
                    if abs(loc[1]-room['h'])>2.:continue
                    rx,ry,rz=local(room,loc)
                    if abs(rx)<room['w']/2+.15 and abs(rz)<room['d']/2+.15:
                        placed.append((room['room_id'],key,(rx,ry,rz),pose,model))
        check(p==pos+address+length,'instance block')
    return rooms,records,candidates,placed

def raw_assets(project,ids,pristine=True):
    """Use the same immutable input records as RubyWorld/refine.py when available."""
    source=Path(project)/'Utilities'/'RubyWorld'/'Source'
    originals=source/'Originals'
    inventory=json.loads((source/'world.json').read_bytes())
    checks={int(r['asset']):r['original'] for r in inventory.get('refinements',[])}
    with (source/'World.rbg').open('rb') as f:
        sig,ver,n=struct.unpack('<4sII',f.read(12))
        check(sig==b'RGB5' and ver==2,'unexpected RBG')
        for index in range(n):
            uid,flags,mask,raw_size,compressed_size,crc=HEADER.unpack(f.read(24))
            check(uid==index,'bad RBG order')
            if uid not in ids:
                f.seek(compressed_size,1)
                continue
            raw=zlib.decompress(f.read(compressed_size))
            check(len(raw)==raw_size and zlib.crc32(raw)==crc,'bad asset '+str(uid))
            if pristine:
                saved=originals/f'{uid:05}.z'
                if saved.exists():
                    raw=zlib.decompress(saved.read_bytes())
                    check(zlib.crc32(raw)==checks.get(uid,crc),'pristine checksum '+str(uid))
                elif uid in checks:
                    raise ValueError('RubyQin: missing Original for '+str(uid))
            yield uid,raw

def legacy(r):
    z=r['d']*.5-.6455
    yield 13,.916,z,.666,.0445,.155
    for j in range(7):
        yield 30,.969,z-.109+j*.035,.630,.003,.0025

def matches(v,r,origin,i):
    if i+192>len(v):return False
    for n,(key,y,z,w,h,d) in enumerate(legacy(r)):
        signs=set()
        for p in v[i+24*n:i+24*(n+1)]:
            if p[8]!=key or p[9]!=0:return False
            x0,y0,z0=local(r,xyz(origin,p))
            if max(abs(abs(x0)-w),abs(abs(y0-y)-h),abs(abs(z0-z)-d))>.00009:return False
            signs.add((x0>0,y0>y,z0>z))
        if len(signs)!=8:return False
    return True

def locate(raw,origin,rooms):
    found={}
    for mode,n,count,offset,first,tri,end in parts(raw):
        if mode!=0:continue
        v=list(VERT.iter_unpack(memoryview(raw)[first:tri]))
        p=0
        while p+192<=n:
            if v[p][8]==13 and v[p+23][8]==13 and v[p+24][8]==30 and v[p+191][8]==30:
                for r in rooms:
                    if matches(v,r,origin,p):
                        check(r['room_id'] not in found,'duplicate qin')
                        found[r['room_id']]=p
                        p+=191
                        break
            p+=1
    return found

def prepare(project):
    global ROOMS,RECORDS,placements
    project=Path(project)
    PLANS.clear();REPORT.clear()
    ROOMS,RECORDS,tiles,placements=read_index(project)
    matches_by_room={}
    for uid,raw in raw_assets(project,tiles):
        origin,nearby=tiles[uid]
        found=locate(raw,origin,nearby)
        if not found:continue
        for idx,j in found.items():
            check(idx not in matches_by_room,'duplicate music room '+str(idx))
            matches_by_room[idx]=(uid,j)
        PLANS[uid]=(origin,[r for r in nearby if r['room_id'] in found])
    missing=[r['room_id'] for r in ROOMS if r['room_id'] not in matches_by_room]
    check(not missing,('missing qin',missing))
    for r in ROOMS:
        uid,j=matches_by_room[r['room_id']]
        desk=[(name,p,tr) for i,name,p,tr,ref in placements if i==r['room_id'] and name=='desk']
        chair=[p for i,name,p,tr,ref in placements if i==r['room_id'] and name=='chair']
        check(len(desk)==len(chair)==int(not(r['front'] and r['back'])),('desk count',r['room_id']))
        if desk:
            _,(dx,dy,dz),pose=desk[0]
            expected=-r['d']*.5+1.6765 if r['front'] else r['d']*.5-.6345
            check(max(abs(dx),abs(dy),abs(dz-expected))<.0001,(r['name'],desk[0]))
            check(all(abs(a-1.)<.0001 for a in pose[7:]),'unexpected desk scale')
            check(chair[0][2]<dz-.92,'chair alignment')
            layout='ledge'
            x,y,z,angle=dx,dy+.865,dz-.428,pi
        else:
            layout='table'
            x,y,z,angle=r['w']*.5-.394,.754,-.37,-pi*.5
        r['layout']=layout
        r['pose']=(x,y,z,angle)
        base=world(r,x,y,z)
        old=world(r,0,.916,r['d']*.5-.6455)
        REPORT.append(dict(room_id=r['room_id'],building=r['building'],room=r['name'],floor=r['level'],
                           origin='front' if r['front'] else 'window',asset=uid,first_old_vertex=j,
                           layout=layout,desk=list(desk[0][1]) if desk else None,
                           old_center_m=old,bearing_m=base,ue_cm=[-base[2]*100,base[0]*100,base[1]*100],
                           yaw_deg=-(r['r']+angle)*180/pi))
    return tuple(sorted(PLANS))

def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(a,s):return tuple(x*s for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]
def unit(a):
    return mul(a,1./sqrt(dot(a,a)))

# The piece builder operates in an instrument frame. A player facing the
# strings sees the head on their right (+X), the closest string at +Z.
UP=(0,1,0)
GOLD=(1.07,.97,.82)
RED=(.91,.71,.61)
DARK=(.66,.69,.75)
WOOD=(.97,.87,.78)
JADE=(.83,.98,.93)
HUI=(1/8,1/6,1/5,1/4,1/3,2/5,1/2,3/5,2/3,3/4,4/5,5/6,7/8)
BODY=(
    (-.5675,.069),(-.552,.069),(-.495,.0685),(-.477,.066),
    (-.466,.059),(-.452,.057),(-.337,.060),(-.323,.063),
    (-.314,.070),(-.304,.072),(-.220,.0735),(-.104,.077),
    (.035,.081),(.16,.0855),(.238,.0875),(.272,.0875),
    (.283,.085),(.292,.076),(.304,.071),(.415,.070),
    (.431,.073),(.441,.0815),(.454,.084),(.524,.084),(.5675,.084))
def surface(z):return .078-1.88*z*z

class Mesh:
    def __init__(self):
        self.vertices=[]
        self.triangles=[]
        self.sections={}
    def tag(self,name):self.sections[name]=len(self.vertices)
    def vertex(self,p,n,uv,key,tint,fx=0):
        idx=len(self.vertices)
        self.vertices.append((p,n,uv,key,tint,fx))
        return idx
    def tri(self,a,b,c):
        p,n,*_=self.vertices[a]
        q=self.vertices[b][0];r=self.vertices[c][0]
        g=cross(sub(q,p),sub(r,p))
        check(dot(g,g)>1.e-20,('degenerate',a,b,c))
        if dot(g,n)<0:b,c=c,b
        self.triangles.append((a,b,c))
    def quad(self,a,b,c,d):
        self.tri(a,b,c);self.tri(a,c,d)
    def face(self,pts,desired,key=13,col=WOOD,scale=1.,fx=0):
        n=unit(cross(sub(pts[1],pts[0]),sub(pts[2],pts[0])))
        if dot(n,desired)<0:n=mul(n,-1)
        i=len(self.vertices)
        length=sqrt(dot(sub(pts[1],pts[0]),sub(pts[1],pts[0])))/scale
        width=sqrt(dot(sub(pts[-1],pts[0]),sub(pts[-1],pts[0])))/scale
        for p,uv in zip(pts,((0,0),(length,0),(length,width),(0,width))):
            self.vertex(p,n,uv,key,col,fx)
        if len(pts)==4:self.quad(i,i+1,i+2,i+3)
        else:self.tri(i,i+1,i+2)
    def box(self,center,size,key=13,col=WOOD,scale=.65,fx=0):
        for j in range(3):
            u,v=((2,1),(0,2),(0,1))[j]
            for d in (-1,1):
                direct=[0.,0.,0.];direct[j]=d
                pts=[]
                for a,b in ((-1,-1),(1,-1),(1,1),(-1,1)):
                    q=list(center)
                    q[j]+=size[j]*d*.5;q[u]+=size[u]*a*.5;q[v]+=size[v]*b*.5
                    pts.append(tuple(q))
                self.face(pts,direct,key,col,scale,fx)
    def rod(self,p,q,rad,key=13,col=WOOD,sides=8,end=None,fx=0):
        axis=unit(sub(q,p))
        x=unit(cross(axis,UP if abs(axis[1])<.91 else (1,0,0)))
        z=cross(axis,x)
        i=len(self.vertices)
        for j in range(sides+1):
            angle=j*2*pi/sides
            n=add(mul(x,cos(angle)),mul(z,sin(angle)))
            for k,o in enumerate((p,q)):
                self.vertex(add(o,mul(n,rad if k==0 or end is None else end)),
                            n,(j/sides,.8*k),key,col,fx)
            a=i+2*j
            if j:self.quad(a-2,a-1,a+1,a)
        for k in (0,1):
            ni=mul(axis,(-1,1)[k])
            start=len(self.vertices)
            for j in range(sides):
                p0=self.vertices[i+2*j+k][0]
                self.vertex(p0,ni,(.5+.49*cos(j*2*pi/sides),.5+.49*sin(j*2*pi/sides)),key,col,fx)
            for j in range(1,sides-1):self.tri(start,start+j,start+j+1)
    def body(self):
        self.tag('black_lacquer')
        # Arched paulownia face, flat underside and gently rounded bevels.
        rows=[]
        for x,w in BODY:
            strips=[]
            for f in (-1,-.90,-.75,-.60,-.45,-.30,-.15,0,.15,.30,.45,.60,.75,.90,1):
                z=f*(w-.0022)
                strips.append(self.vertex((x,surface(z),z),unit((0,1,3.76*z)),
                                        (z/.49,x/.88),13,DARK))
            rows.append(strips)
        for prev,row in zip(rows,rows[1:]):
            for i in range(len(row)-1):
                self.quad(prev[i],row[i],row[i+1],prev[i+1])
        def section(x,w,s):
            return ((x,.033,s*(w-.0016)),(x,.0346,s*w),(x,surface(w-.0022)-.0022,s*w),
                    (x,surface(w-.0022),s*(w-.0022)))
        for (a,b),(x,w) in zip(BODY,BODY[1:]):
            for s in (-1,1):
                first,second=section(a,b,s),section(x,w,s)
                for j in range(3):
                    self.face((first[j],second[j],second[j+1],first[j+1]),(0,j-1,s),13,DARK)
                # Fine binding follows the waist, not a flat plane across cutaways.
                self.face(((a,.038,s*(b+.00012)),(x,.038,s*(w+.00012)),
                           (x,.0391,s*(w+.00012)),(a,.0391,s*(b+.00012))),(0,0,s),30,(.79,.62,.41))
            self.face((section(a,b,-1)[0],section(x,w,-1)[0],section(x,w,1)[0],
                       section(a,b,1)[0]),(0,-1,0),13,DARK)
        for j,s in ((0,-1),(-1,1)):
            x,w=BODY[j]
            edge=list(section(x,w,-1)[:-1])+[self.vertices[k][0] for k in rows[j]]+list(reversed(section(x,w,1)[:-1]))
            for a,b in zip(edge,edge[1:]+edge[:1]):
                self.face(((x,.046,0),a,b),(s,0,0),13,DARK)
    def bridge(self,x,w,rise,depth):
        # Both bridges are curved to follow the crown of the soundboard.
        samples=[-w+i*w/8 for i in range(17)]
        def xy(z):
            return ((x-depth*.5,surface(z)-.001,z),(x-depth*.5,surface(z)+rise-.0015,z),
                    (x,surface(z)+rise,z),(x+depth*.5,surface(z)+rise-.0015,z),
                    (x+depth*.5,surface(z)-.001,z))
        for a,b in zip(samples,samples[1:]):
            p,q=xy(a),xy(b)
            for k in range(4):
                self.face((p[k],q[k],q[k+1],p[k+1]),((1 if k==3 else -1),int(k in (1,2)),0),13,RED)
        for z in (-w,w):
            p=xy(z)
            self.face((p[0],p[1],p[3],p[4]),(0,0,z),13,RED)
            self.face((p[1],p[2],p[3]),(0,0,z),13,RED)
    def strings(self):
        self.tag('sandalwood')
        self.bridge(.513,.067,.0088,.011)
        self.bridge(-.552,.041,.0042,.007)
        for i in range(7):
            self.tag('silk_'+str(i+1))
            z0,z1=(i-3)*.01435,(i-3)*.00855
            radius=.00088-.000061*i
            a=(.513,surface(z0)+.0088+radius*.72,z0)
            b=(-.552,surface(z1)+.0042+radius*.72,z1)
            col=(1.04,1.,.91)
            self.rod(a,b,radius,29,col,6)
            self.rod(a,(.532,surface(z0)+.0003,z0),radius,29,col,5)
            self.rod(b,(-.568,surface(z1)+.0005,z1),radius,29,col,5)
            self.rod((.532,.033,z0),(.532,.011,z0),.00515,9,JADE,8,.0041,3)
            self.rod((.532,.016,z0),(.532,.0146,z0),.0051,30,GOLD,8)
        for j,fraction in enumerate(HUI):
            self.tag('hui_'+str(j+1))
            x=.513-1.065*fraction
            z=-.055
            radius=.0054 if j==6 else .0041
            y=surface(z)+.00047
            self.rod((x,y-.0018,z+.00019),(x,y,z),radius,30,GOLD,12)
    def trim(self):
        self.tag('gold_sprigs')
        # Three original flowering sprays, on the near rim clear of the strings.
        for x,z in ((-.411,.040),(-.108,.049),(.169,.058)):
            for j in range(6):
                def pt(a):
                    k=z+.0054*sin(5.*a)
                    return (x+.073*a,surface(k)+.00042,k)
                self.rod(pt(j/6),pt((j+1)/6),.00062,30,GOLD,4)
            for f in (.28,.78):
                center=pt(f)
                for j in range(5):
                    a=j*2*pi/5
                    u=center[0]+.0046*cos(a);v=center[2]+.0046*sin(a)
                    self.rod((u,surface(v)-.0004,v),(u,surface(v)+.00051,v),.0028,30,GOLD,6)
                self.rod((center[0],center[1]-.001,center[2]),(center[0],center[1]+.00032,center[2]),.00255,14,(1.11,.84,.69),7)
        self.tag('jade_feet')
        for s in (-1,1):
            z=s*.034
            self.rod((-.28,.003,z),(-.28,.033,z),.011,9,JADE,10,.0085,3)
            self.rod((-.28,0,z),(-.28,.003,z),.013,36,(.84,.93,.86),10)
        self.box((.453,.003,0),(.039,.006,.145),36,(.73,.98,1.))
        self.box((.453,.0195,0),(.026,.027,.134),13,RED)
        self.box((.453,.014,0),(.027,.0018,.135),30,GOLD)
    def furniture(self,layout):
        self.tag('support')
        if layout=='ledge':
            # The only contact band on the desk is the empty front border,
            # between 34.4 and 38.4 cm from the desk centre. Nothing is removed.
            self.box((0,-.011,0),(1.34,.022,.208),12,WOOD)
            self.box((0,-.0235,-.062),(1.259,.003,.036),13,WOOD)
            self.box((0,-.012,.1047),(1.324,.002,.0014),30,GOLD)
            for s in (-1,1):
                x=s*.565
                self.box((x,-.0435,-.032),(.037,.043,.012),13,WOOD)
                self.box((x,-.027,.021),(.037,.01,.094),13,WOOD)
                self.rod((x,-.058,-.028),(x,-.03,.047),.006,31,WOOD,7)
        else:
            # The existing board floor in each of the four through rooms is
            # 1 mm below room.h. Keep its legs off the raised central rugs.
            self.box((0,-.02,0),(1.436,.04,.444),11,WOOD)
            self.box((0,-.047,0),(1.416,.014,.428),13,WOOD)
            for s in (-1,1):
                self.box((0,-.088,s*.177),(1.231,.068,.026),12,WOOD)
                self.box((0,-.076,s*.191),(1.222,.003,.002),30,GOLD)
                self.box((s*.643,-.087,0),(.028,.066,.290),12,WOOD)
                self.box((s*.643,-.571,0),(.032,.037,.290),12,WOOD)
                for side in (-1,1):
                    x,z=s*.643,side*.177
                    self.box((x,-.399, z),(.064,.690,.064),13,WOOD)
                    self.box((x,-.7495,z),(.068,.011,.068),31,WOOD)
                    self.box((x,-.153,z),(.065,.0035,.065),30,GOLD)
                    self.rod((s*.607,-.198,z),(s*.508,-.119,z),.012,13,WOOD,7)

def make_model(layout):
    m=Mesh()
    m.body()
    m.strings()
    m.trim()
    m.furniture(layout)
    return m

_models={}
def model(layout):
    if layout not in _models:_models[layout]=make_model(layout)
    return _models[layout]

def transformed(room,origin):
    x0,y0,z0,yaw=room['pose']
    q=world(room,x0,y0,z0)
    a,b=cos(room['r']+yaw),sin(room['r']+yaw)
    data=bytearray()
    for (x,y,z),(u,v,w),uv,key,col,fx in model(room['layout']).vertices:
        # Godot -> UE has negative determinant. The UE convention is
        # Cross(P2-P0,P1-P0), so the source cross product is already correct.
        data.extend(VERT.pack((origin[2]-q[2]+b*x-a*z)*100.,(q[0]-origin[0]+a*x+b*z)*100.,
                              (q[1]+y)*100.,b*u-a*w,a*u+b*w,v,*uv,key,fx,*col,1.))
    return bytes(data)

def patch(id,record,raw):
    if id not in PLANS:return raw
    origin,rooms=PLANS[id]
    check(record['key']==RECORDS[id]['key'],('wrong asset',id))
    source=locate(raw,origin,rooms)
    packed={r['room_id']:transformed(r,origin) for r in rooms}
    if not source and all(v[:VERT.size*192] in raw for v in packed.values()):
        return raw
    check(len(source)==len(rooms),('incomplete source',id,source))
    result=bytearray(raw[:4])
    for mode,n,count,offset,first,tri,end in parts(raw):
        if mode!=0:
            result.extend(raw[offset:end])
            continue
        points=bytearray(raw[first:tri]);faces=bytearray(raw[tri:end])
        original=list(FACE.iter_unpack(faces))
        for r in rooms:
            mesh=model(r['layout'])
            data=packed[r['room_id']]
            start=source[r['room_id']]
            slots=[j for j,indices in enumerate(original) if any(start<=k<start+192 for k in indices)]
            check(len(slots)==96 and all(start<=k<start+192 for j in slots for k in original[j]),
                  ('unexpected topology',id,start))
            # Retain every foreign vertex, index, and triangle at its original ordinal.
            points[start*VERT.size:(start+192)*VERT.size]=data[:192*VERT.size]
            shift=len(points)//VERT.size-192
            points.extend(data[192*VERT.size:])
            for j,face in enumerate(mesh.triangles):
                indices=tuple(k+(start if k<192 else shift) for k in face)
                if j<96: FACE.pack_into(faces,slots[j]*FACE.size,*indices)
                else: faces.extend(FACE.pack(*indices))
        result.extend(FACE.pack(0,len(points)//VERT.size,len(faces)//4))
        result.extend(points);result.extend(faces)
    return bytes(result)
